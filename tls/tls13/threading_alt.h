#ifndef QTH_THREADING_ALT_H
#define QTH_THREADING_ALT_H
#include "qosa_sys.h"

typedef qosa_mutex_t mbedtls_platform_mutex_t;
struct qth_waiter;
typedef struct {
    qosa_mutex_t lock;
    struct qth_waiter *head;
} mbedtls_platform_condition_variable_t;
#endif
