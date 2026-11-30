/* Keep certificate dates on the EC718 UTC clock. */
#include "qosa_rtc.h"
#include "mbedtls/platform_util.h"
#include "mbedtls/platform_time.h"
#include "mbedtls/platform.h"
#include "psa/crypto.h"
#include "mbedtls/private/entropy.h"
#include <limits.h>

int qth_tls_read_entropy(unsigned char *buffer, size_t length);

time_t qth_tls_time(time_t *out)
{
    time_t now = (time_t)qosa_get_system_time_seconds();
    if (out != NULL) {
        *out = now;
    }
    return now;
}

struct tm *mbedtls_platform_gmtime_r(const mbedtls_time_t *input, struct tm *result)
{
    static const int start_of_month[] = {0,31,59,90,120,151,181,212,243,273,304,334};
    qosa_rtc_time_t utc;
    if (input == NULL || result == NULL) {
        return NULL;
    }
    qosa_time_t seconds = *input;
    if (qosa_rtc_gmtime_r(&seconds, &utc) == NULL || utc.tm_mon < 0 || utc.tm_mon >= 12) {
        return NULL;
    }
    int year = utc.tm_year + 1900;
    result->tm_sec = utc.tm_sec;
    result->tm_min = utc.tm_min;
    result->tm_hour = utc.tm_hour;
    result->tm_mday = utc.tm_mday;
    result->tm_mon = utc.tm_mon;
    result->tm_year = utc.tm_year;
    result->tm_wday = utc.tm_wday;
    result->tm_yday = start_of_month[utc.tm_mon] + utc.tm_mday - 1;
    if (utc.tm_mon > 1 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) {
        ++result->tm_yday;
    }
    result->tm_isdst = 0;
    return result;
}

int mbedtls_platform_get_entropy(psa_driver_get_entropy_flags_t flags, size_t *estimate_bits,
                                 unsigned char *output, size_t length)
{
    if (estimate_bits == NULL) {
        return PSA_ERROR_INVALID_ARGUMENT;
    }
    *estimate_bits = 0;
    if (flags != 0) {
        return PSA_ERROR_NOT_SUPPORTED;
    }
    if ((output == NULL && length != 0) || length > SIZE_MAX / CHAR_BIT) {
        return PSA_ERROR_INVALID_ARGUMENT;
    }
    if (qth_tls_read_entropy(output, length) != 0) {
        mbedtls_platform_zeroize(output, length);
        return MBEDTLS_ERR_ENTROPY_SOURCE_FAILED;
    }
    *estimate_bits = length * CHAR_BIT;
    return 0;
}
