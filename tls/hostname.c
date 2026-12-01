/* Build the SDK's hostname verifier in this translation unit. Only the
 * client name check is retained by the linker. The SDK keeps it static. */
#include "x509_crt.c"
#include <stddef.h>

_Static_assert(offsetof(mbedtls_x509_name, val) == 12 &&
               offsetof(mbedtls_x509_name, next) == 24 &&
               offsetof(mbedtls_x509_sequence, next) == 12, "EC718 ASN.1 list ABI");

void qth_sdk_check_hostname(const mbedtls_x509_name *subject, const mbedtls_x509_sequence *san,
                            int has_san, const char *hostname, uint32_t *flags)
{
    mbedtls_x509_crt view = {0};
    view.subject = *subject;
    view.subject_alt_names = *san;
    view.ext_types = has_san ? MBEDTLS_X509_EXT_SUBJECT_ALT_NAME : 0;
    x509_crt_verify_name(&view, hostname, flags);
}
