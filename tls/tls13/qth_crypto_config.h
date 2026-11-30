#ifndef QTH_CRYPTO_CONFIG_H
#define QTH_CRYPTO_CONFIG_H
#include <time.h>
#include "qosa_def.h"

#undef MBEDTLS_SELF_TEST
#undef MBEDTLS_FS_IO
#define MBEDTLS_PLATFORM_MEMORY
#define MBEDTLS_PLATFORM_CALLOC_MACRO qosa_calloc
#define MBEDTLS_PLATFORM_FREE_MACRO qosa_free
#define MBEDTLS_PLATFORM_GMTIME_R_ALT
#define MBEDTLS_PLATFORM_TIME_MACRO qth_tls_time
#define MBEDTLS_THREADING_C
#define MBEDTLS_THREADING_ALT

time_t qth_tls_time(time_t *value);
#endif
