/* P4 passes five SDK functions by address. Bind these callbacks when P4
 * registers them, before the separate platform TLS engine calls them. */
#include <stddef.h>

typedef int (*rng_fn)(void *, unsigned char *, size_t);
typedef int (*send_fn)(void *, const unsigned char *, size_t);
typedef int (*recv_fn)(void *, unsigned char *, size_t);
typedef int (*timeout_fn)(void *, unsigned char *, size_t, unsigned int);

extern int __wrap_mbedtls_entropy_func(void *, unsigned char *, size_t);
extern int __wrap_mbedtls_net_send(void *, const unsigned char *, size_t);
extern int __wrap_mbedtls_net_recv(void *, unsigned char *, size_t);
extern int __wrap_mbedtls_net_recv_timeout(void *, unsigned char *, size_t, unsigned int);

extern int mbedtls_net_send(void *, const unsigned char *, size_t);
extern int mbedtls_net_recv(void *, unsigned char *, size_t);
extern int mbedtls_net_recv_timeout(void *, unsigned char *, size_t, unsigned int);

#if QTH_APP_TLS13
#define client_seed qth_compat_ctr_drbg_seed
#define client_entropy qth_compat_entropy_func
#define client_set_bio qth_compat_ssl_set_bio
#else
#define client_seed __real_mbedtls_ctr_drbg_seed
#define client_entropy qth_native_entropy_func
#define client_set_bio __real_mbedtls_ssl_set_bio
#endif

extern int client_seed(void *, rng_fn, void *, const unsigned char *, size_t);
extern int client_entropy(void *, unsigned char *, size_t);
extern void client_set_bio(void *, void *, send_fn, recv_fn, timeout_fn);

int qth_bind_seed(void *drbg, rng_fn entropy, void *ctx, const unsigned char *custom, size_t len)
{
    if (entropy == __wrap_mbedtls_entropy_func) {
        entropy = client_entropy;
    }
    return client_seed(drbg, entropy, ctx, custom, len);
}

void qth_bind_bio(void *ssl, void *ctx, send_fn send, recv_fn recv, timeout_fn timeout)
{
    if (send == __wrap_mbedtls_net_send) {
        send = mbedtls_net_send;
    }
    if (recv == __wrap_mbedtls_net_recv) {
        recv = mbedtls_net_recv;
    }
    if (timeout == __wrap_mbedtls_net_recv_timeout) {
        timeout = mbedtls_net_recv_timeout;
    }
    client_set_bio(ssl, ctx, send, recv, timeout);
}

#if QTH_APP_TLS13
extern int __wrap_mbedtls_ctr_drbg_random(void *, unsigned char *, size_t);
extern int qth_compat_ctr_drbg_random(void *, unsigned char *, size_t);
extern void qth_compat_ssl_conf_rng(void *, rng_fn, void *);
extern int qth_compat_pk_parse_key(void *, const unsigned char *, size_t,
                                   const unsigned char *, size_t, rng_fn, void *);

static rng_fn client_rng(rng_fn rng)
{
    return rng == __wrap_mbedtls_ctr_drbg_random ? qth_compat_ctr_drbg_random : rng;
}

void qth_bind_rng(void *cfg, rng_fn rng, void *ctx)
{
    qth_compat_ssl_conf_rng(cfg, client_rng(rng), ctx);
}

int qth_bind_key(void *pk, const unsigned char *key, size_t key_len,
                 const unsigned char *pwd, size_t pwd_len, rng_fn rng, void *ctx)
{
    return qth_compat_pk_parse_key(pk, key, key_len, pwd, pwd_len, client_rng(rng), ctx);
}
#endif
