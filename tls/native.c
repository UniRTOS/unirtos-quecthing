/* Only the P4 library's calls are redirected here. The EC718 platform owns
 * the SSL, certificate and key contexts and performs the TLS handshake. */
#include "mbedtls/ssl.h"
#include "mbedtls/oid.h"
#include "mbedtls/pk.h"
#include "mbedtls/x509_crt.h"
#include "mbedtls/md.h"
#include "psa/crypto.h"
#include "mbedtls/entropy.h"
#include <stddef.h>

int qth_tls_read_entropy(unsigned char *out, size_t length);
typedef int (*qth_rng_fn)(void *, unsigned char *, size_t);
extern const mbedtls_md_info_t qth_sdk2_sha256_info __asm__("mbedtls_sha256_info");
void qth_sdk_check_hostname(const mbedtls_x509_name *, const mbedtls_x509_sequence *,
                            int, const char *, uint32_t *);

_Static_assert(sizeof(mbedtls_ssl_context) == 320 && sizeof(mbedtls_ssl_config) == 176 &&
               sizeof(mbedtls_x509_crt) == 404 && sizeof(mbedtls_pk_context) == 8,
               "P4 and EC718 TLS contexts must match");
_Static_assert(offsetof(mbedtls_ssl_context, MBEDTLS_PRIVATE(conf)) == 0 &&
               offsetof(mbedtls_ssl_context, MBEDTLS_PRIVATE(hostname)) == 228 &&
               offsetof(mbedtls_x509_crt, subject) == 112 &&
               offsetof(mbedtls_x509_crt, subject_alt_names) == 248 &&
               offsetof(mbedtls_x509_crt, MBEDTLS_PRIVATE(ext_types)) == 344 &&
               offsetof(mbedtls_x509_name, val) == 12 && offsetof(mbedtls_x509_name, next) == 24 &&
               offsetof(mbedtls_x509_sequence, next) == 12, "EC718 peer-name ABI");

const mbedtls_md_info_t *qth_native_md_info_from_type(int type)
{
    /* The closed caller uses the mbedTLS 3 SHA-256 identifier (9). */
    return type == 9 ? &qth_sdk2_sha256_info : NULL;
}

int qth_native_entropy_func(void *ctx, unsigned char *out, size_t length)
{
    (void)ctx;
    return qth_tls_read_entropy(out, length) == 0 ? 0 : MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
}

int qth_native_ssl_config_defaults(mbedtls_ssl_config *conf, int endpoint, int transport, int preset)
{
    if (psa_crypto_init() != 0) {
        return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
    }
    int rc = mbedtls_ssl_config_defaults(conf, endpoint, transport, preset);
    if (rc == 0 && endpoint == MBEDTLS_SSL_IS_CLIENT && transport == MBEDTLS_SSL_TRANSPORT_STREAM) {
        mbedtls_ssl_conf_min_tls_version(conf, MBEDTLS_SSL_VERSION_TLS1_2);
        mbedtls_ssl_conf_max_tls_version(conf, MBEDTLS_SSL_VERSION_TLS1_2);
    }
    return rc;
}

void qth_native_ssl_conf_authmode(mbedtls_ssl_config *conf, int mode)
{
    /* P4 also issues VERIFY_NONE when no CA or PSK was configured. */
    mbedtls_ssl_conf_authmode(conf, mode == MBEDTLS_SSL_VERIFY_NONE ? MBEDTLS_SSL_VERIFY_REQUIRED : mode);
}

int qth_native_x509_crt_parse(mbedtls_x509_crt *crt, const unsigned char *pem, size_t length)
{
    return length == 1 && pem != NULL && pem[0] == 0 ? 0 : mbedtls_x509_crt_parse(crt, pem, length);
}

int qth_native_pk_parse_key(mbedtls_pk_context *pk, const unsigned char *key, size_t length,
                            const unsigned char *pwd, size_t pwd_length, qth_rng_fn rng, void *ctx)
{
    return length == 1 && key != NULL && key[0] == 0 ? 0 :
           mbedtls_pk_parse_key(pk, key, length, pwd, pwd_length, rng, ctx);
}

int qth_native_ssl_conf_own_cert(mbedtls_ssl_config *conf, mbedtls_x509_crt *crt, mbedtls_pk_context *key)
{
    /* The P4 server-authentication path supplies two empty initialized objects.
     * The raw certificate length is at byte eight in both public layouts. */
    _Static_assert(offsetof(mbedtls_x509_crt, raw) + offsetof(mbedtls_x509_buf, len) == 8, "EC718 certificate ABI");
    if (crt == NULL || key == NULL) {
        return MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
    }
    int empty_cert = crt->raw.len == 0;
    int empty_key = mbedtls_pk_get_type(key) == MBEDTLS_PK_NONE;
    if (empty_cert || empty_key) {
        return empty_cert && empty_key ? 0 : MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
    }
    return mbedtls_ssl_conf_own_cert(conf, crt, key);
}

static int check_peer_name(void *hostname, mbedtls_x509_crt *crt, int depth, uint32_t *flags)
{
    if (depth == 0) {
        qth_sdk_check_hostname(&crt->subject, &crt->subject_alt_names,
                               mbedtls_x509_crt_has_ext_type(crt, MBEDTLS_X509_EXT_SUBJECT_ALT_NAME),
                               hostname, flags);
    }
    return 0;
}

int qth_native_ssl_set_hostname(mbedtls_ssl_context *ssl, const char *hostname)
{
    if (hostname == NULL || hostname[0] == 0) {
        return MBEDTLS_ERR_SSL_BAD_INPUT_DATA;
    }
    int rc = mbedtls_ssl_set_hostname(ssl, hostname);
    if (rc == 0) {
        /* Each P4 socket owns a mutable config. Bind its copied hostname
         * before the handshake and preserve all platform verification flags. */
        mbedtls_ssl_config *conf = (mbedtls_ssl_config *)ssl->MBEDTLS_PRIVATE(conf);
        mbedtls_ssl_conf_verify(conf, check_peer_name, ssl->MBEDTLS_PRIVATE(hostname));
    }
    return rc;
}
