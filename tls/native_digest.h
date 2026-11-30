/* The P4 signing helper uses only SHA-256. Build the SDK's matching
 * MD/HMAC functions together so digest contexts never cross TLS versions. */
#ifndef QTH_NATIVE_DIGEST_H
#define QTH_NATIVE_DIGEST_H
/* The SDK 2.x headers include mbedtls/config.h directly. */
#define MBEDTLS_CONFIG_H
#include "qosa_def.h"
#define MBEDTLS_MD_C
#define MBEDTLS_SHA256_C
#define MBEDTLS_PLATFORM_C
#define MBEDTLS_PLATFORM_MEMORY
#define MBEDTLS_PLATFORM_CALLOC_MACRO qosa_calloc
#define MBEDTLS_PLATFORM_FREE_MACRO qosa_free
#endif
