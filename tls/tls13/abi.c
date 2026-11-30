/* P4 EC718 supplies mbedTLS 3.6.5 buffers; the SDK APP uses mbedTLS 4.0.
 * The P4 client only inspects the socket fd directly. Keep the larger v4
 * objects behind handles, and allocate in operations that can report errors.
 */
/* This SDK provides the HMAC setup helper in its bundled md.h under this switch. */
#define MBEDTLS_DECLARE_PRIVATE_IDENTIFIERS
#include "port.h"
#include "mbedtls/ssl.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/pk.h"
#include "mbedtls/md.h"
#include "mbedtls/private/entropy.h"
#include "mbedtls/private/ctr_drbg.h"
#include "psa/crypto.h"
#include <stddef.h>
#include <stdint.h>

typedef struct { mbedtls_ssl_context *value; } ssl_handle;
typedef struct { mbedtls_x509_crt *value; } crt_handle;
typedef struct { mbedtls_pk_context *value; } pk_handle;
typedef struct { mbedtls_ctr_drbg_context *value; } rng_handle;
typedef struct { unsigned int initialized; } entropy_handle;
typedef int (*rng_callback)(void *, unsigned char *, size_t);

typedef struct {
    mbedtls_ssl_config value;
    int valid_rng;
    int invalid_crl;
    int has_roots;
    int has_psk;
} client_config;

/* Sizes and alignments of the original caller's ARM objects. The digest
 * selector is used by the closed archive to produce its login signature. */
_Static_assert(sizeof(client_config) <= 176 && __alignof__(client_config) <= 4, "P4 SSL config changed");
_Static_assert(offsetof(client_config, value) == 0, "direct SDK config calls require offset zero");
_Static_assert(sizeof(entropy_handle) <= 420 && __alignof__(entropy_handle) <= 4, "P4 entropy ABI");
_Static_assert(sizeof(mbedtls_md_context_t) <= 12 && __alignof__(mbedtls_md_context_t) <= 4, "P4 digest ABI");
_Static_assert(sizeof(void *) == 4 && MBEDTLS_MD_SHA256 == 9, "P4 ARM digest ABI");

/* P4 initializes its entropy buffer twice before seeding a connection.
 * The SDK 4 PSA DRBG owns the hardware entropy state. This handle has no
 * heap or mutex to leak when the P4 code reinitializes an unused buffer. */
void qth_compat_entropy_init(entropy_handle *entropy)
{
    entropy->initialized = 1;
}

void qth_compat_entropy_free(entropy_handle *entropy)
{
    if (entropy != NULL) {
        entropy->initialized = 0;
    }
}

int qth_compat_entropy_func(void *context, unsigned char *output, size_t length)
{
    entropy_handle *entropy = context;
    if (entropy == NULL || !entropy->initialized || qth_tls_crypto_ready() != PSA_SUCCESS) {
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    }
    return psa_generate_random(output, length) == PSA_SUCCESS ? 0 : MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
}

int qth_compat_md_setup(mbedtls_md_context_t *ctx, const mbedtls_md_info_t *md, int hmac)
{
    /* The bundled SDK 4 splits the v3 HMAC setup into two APIs. The stock
     * EC718 software SHA-256 path can sign before the network is up. */
    int status = mbedtls_md_setup(ctx, md, 0);
    if (status == 0 && hmac) {
        status = mbedtls_md_hmac_setup(ctx, md);
    }
    return status;
}

void qth_compat_ctr_drbg_init(rng_handle *rng)
{
    rng->value = NULL;
}

void qth_compat_ctr_drbg_free(rng_handle *rng)
{
    if (rng != NULL && rng->value != NULL) {
        mbedtls_ctr_drbg_free(rng->value);
        qosa_free(rng->value);
        rng->value = NULL;
    }
}

int qth_compat_ctr_drbg_seed(rng_handle *rng, rng_callback entropy, void *context,
                             const unsigned char *personalization, size_t length)
{
    if (rng == NULL || rng->value != NULL || qth_tls_crypto_ready() != PSA_SUCCESS) {
        return MBEDTLS_ERR_CTR_DRBG_ENTROPY_SOURCE_FAILED;
    }
    rng->value = qosa_calloc(1, sizeof(*rng->value));
    if (rng->value == NULL) {
        return MBEDTLS_ERR_CTR_DRBG_ENTROPY_SOURCE_FAILED;
    }
    mbedtls_ctr_drbg_init(rng->value);
    int status = mbedtls_ctr_drbg_seed(rng->value, entropy, context, personalization, length);
    if (status != 0) {
        qth_compat_ctr_drbg_free(rng);
    }
    return status;
}

int qth_compat_ctr_drbg_random(void *context, unsigned char *data, size_t length)
{
    rng_handle *rng = context;
    return rng != NULL && rng->value != NULL
        ? mbedtls_ctr_drbg_random(rng->value, data, length)
        : MBEDTLS_ERR_CTR_DRBG_ENTROPY_SOURCE_FAILED;
}

void qth_compat_pk_init(pk_handle *pk)
{
    pk->value = NULL;
}

void qth_compat_pk_free(pk_handle *pk)
{
    if (pk != NULL && pk->value != NULL) {
        mbedtls_pk_free(pk->value);
        qosa_free(pk->value);
        pk->value = NULL;
    }
}

int qth_compat_pk_parse_key(pk_handle *pk, const unsigned char *key, size_t length,
                           const unsigned char *pwd, size_t pwd_length,
                           rng_callback rng, void *rng_ctx)
{
    /* SDK 4 obtains blinding randomness from its initialized PSA DRBG. */
    if (pk == NULL || pk->value != NULL || qth_tls_crypto_ready() != PSA_SUCCESS ||
        (rng != NULL && (rng != qth_compat_ctr_drbg_random || rng_ctx == NULL))) {
        return MBEDTLS_ERR_PK_BAD_INPUT_DATA;
    }
    /* The P4 credential copy represents an absent client key as an empty PEM. */
    if (length == 1 && key != NULL && key[0] == 0) {
        return 0;
    }
    pk->value = qosa_calloc(1, sizeof(*pk->value));
    if (pk->value == NULL) {
        return MBEDTLS_ERR_PK_ALLOC_FAILED;
    }
    mbedtls_pk_init(pk->value);
    int status = mbedtls_pk_parse_key(pk->value, key, length, pwd, pwd_length);
    if (status != 0) {
        qth_compat_pk_free(pk);
    }
    return status;
}

void qth_compat_x509_crt_init(crt_handle *crt)
{
    crt->value = NULL;
}

void qth_compat_x509_crt_free(crt_handle *crt)
{
    if (crt != NULL && crt->value != NULL) {
        mbedtls_x509_crt_free(crt->value);
        qosa_free(crt->value);
        crt->value = NULL;
    }
}

int qth_compat_x509_crt_parse(crt_handle *crt, const unsigned char *cert, size_t length)
{
    if (crt == NULL || qth_tls_crypto_ready() != PSA_SUCCESS) {
        return MBEDTLS_ERR_X509_BAD_INPUT_DATA;
    }
    if (length == 1 && cert != NULL && cert[0] == 0) {
        return 0;
    }
    if (crt->value == NULL) {
        crt->value = qosa_calloc(1, sizeof(*crt->value));
        if (crt->value == NULL) {
            return MBEDTLS_ERR_X509_ALLOC_FAILED;
        }
        mbedtls_x509_crt_init(crt->value);
    }
    return mbedtls_x509_crt_parse(crt->value, cert, length);
}

void qth_compat_ssl_config_init(client_config *conf)
{
    conf->valid_rng = 0;
    conf->invalid_crl = 0;
    conf->has_roots = 0;
    conf->has_psk = 0;
    mbedtls_ssl_config_init(&conf->value);
}

int qth_compat_ssl_config_defaults(client_config *conf, int endpoint, int transport, int preset)
{
    if (qth_tls_crypto_ready() != PSA_SUCCESS) {
        return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
    }
    int status = mbedtls_ssl_config_defaults(&conf->value, endpoint, transport, preset);
    if (status == 0 && endpoint == MBEDTLS_SSL_IS_CLIENT && transport == MBEDTLS_SSL_TRANSPORT_STREAM) {
        /* This backend is selected for TCP TLS 1.3. */
        mbedtls_ssl_conf_min_tls_version(&conf->value, MBEDTLS_SSL_VERSION_TLS1_3);
        mbedtls_ssl_conf_max_tls_version(&conf->value, MBEDTLS_SSL_VERSION_TLS1_3);
    }
    return status;
}

void qth_compat_ssl_conf_ca_chain(client_config *conf, crt_handle *chain, void *crl)
{
    /* The fixed QuecThing library passes NULL for CRLs and has no CRL API. */
    conf->invalid_crl = crl != NULL;
    conf->has_roots = chain != NULL && chain->value != NULL;
    mbedtls_ssl_conf_ca_chain(&conf->value, chain == NULL ? NULL : chain->value, NULL);
}

int qth_compat_ssl_conf_psk(client_config *conf, const unsigned char *key, size_t key_len,
                            const unsigned char *identity, size_t id_len)
{
    int status = mbedtls_ssl_conf_psk(&conf->value, key, key_len, identity, id_len);
    conf->has_psk = status == 0;
    return status;
}

int qth_compat_ssl_conf_own_cert(client_config *conf, crt_handle *crt, pk_handle *pk)
{
    if (crt == NULL || pk == NULL) {
        return MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
    }
    if (crt->value == NULL && pk->value == NULL) {
        /* The P4 server-auth-only path supplies two initialized empty objects. */
        return 0;
    }
    if (crt->value == NULL || pk->value == NULL) {
        return MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
    }
    return mbedtls_ssl_conf_own_cert(&conf->value, crt->value, pk->value);
}

void qth_compat_ssl_conf_rng(client_config *conf, rng_callback rng, void *context)
{
    /* SDK 4 uses its PSA RNG. Both DRBGs use the same platform entropy
     * provider. Reject a foreign RNG policy at setup instead of ignoring it. */
    rng_handle *handle = context;
    conf->valid_rng = rng == qth_compat_ctr_drbg_random && handle != NULL && handle->value != NULL;
}

void qth_compat_ssl_init(ssl_handle *ssl)
{
    ssl->value = NULL;
}

void qth_compat_ssl_free(ssl_handle *ssl)
{
    if (ssl != NULL && ssl->value != NULL) {
        mbedtls_ssl_free(ssl->value);
        qosa_free(ssl->value);
        ssl->value = NULL;
    }
}

int qth_compat_ssl_setup(ssl_handle *ssl, const client_config *conf)
{
    if (ssl == NULL || ssl->value != NULL || conf == NULL || !conf->valid_rng || conf->invalid_crl ||
        (!conf->has_roots && !conf->has_psk)) {
        return MBEDTLS_ERR_SSL_BAD_CONFIG;
    }
    ssl->value = qosa_calloc(1, sizeof(*ssl->value));
    if (ssl->value == NULL) {
        return MBEDTLS_ERR_SSL_ALLOC_FAILED;
    }
    mbedtls_ssl_init(ssl->value);
    int status = mbedtls_ssl_setup(ssl->value, &conf->value);
    if (status != 0) {
        qth_compat_ssl_free(ssl);
    }
    return status;
}

void qth_compat_ssl_set_bio(ssl_handle *ssl, void *context, mbedtls_ssl_send_t *send_cb,
                            mbedtls_ssl_recv_t *recv_cb, mbedtls_ssl_recv_timeout_t *timeout_cb)
{
    if (ssl != NULL && ssl->value != NULL) {
        mbedtls_ssl_set_bio(ssl->value, context, send_cb, recv_cb, timeout_cb);
    }
}

void qth_compat_ssl_set_timer_cb(ssl_handle *ssl, void *timer,
                                 mbedtls_ssl_set_timer_t *set, mbedtls_ssl_get_timer_t *get)
{
    if (ssl != NULL && ssl->value != NULL) {
        mbedtls_ssl_set_timer_cb(ssl->value, timer, set, get);
    }
}

int qth_compat_ssl_set_hostname(ssl_handle *ssl, const char *name)
{
    return ssl != NULL && ssl->value != NULL ? mbedtls_ssl_set_hostname(ssl->value, name)
                                             : MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
}

int qth_compat_ssl_handshake(ssl_handle *ssl)
{
    return ssl != NULL && ssl->value != NULL ? mbedtls_ssl_handshake(ssl->value)
                                             : MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
}

uint32_t qth_compat_ssl_get_verify_result(const ssl_handle *ssl)
{
    return ssl != NULL && ssl->value != NULL ? mbedtls_ssl_get_verify_result(ssl->value) : UINT32_MAX;
}

int qth_compat_ssl_write(ssl_handle *ssl, const unsigned char *data, size_t length)
{
    return ssl != NULL && ssl->value != NULL ? mbedtls_ssl_write(ssl->value, data, length)
                                             : MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
}

int qth_compat_ssl_read(ssl_handle *ssl, unsigned char *data, size_t length)
{
    return ssl != NULL && ssl->value != NULL ? mbedtls_ssl_read(ssl->value, data, length)
                                             : MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
}

int qth_compat_ssl_close_notify(ssl_handle *ssl)
{
    return ssl != NULL && ssl->value != NULL ? mbedtls_ssl_close_notify(ssl->value)
                                             : MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
}
