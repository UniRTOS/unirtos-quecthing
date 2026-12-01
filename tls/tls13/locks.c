/* Native threading callbacks for the component's private PSA key store. */
#include "port.h"
#include "mbedtls/threading.h"
#include "threading_internal.h"
#include "psa/crypto.h"

struct qth_waiter {
    qosa_sem_t sem;
    struct qth_waiter *next;
};

static int mutex_init(mbedtls_platform_mutex_t *mutex)
{
    *mutex = NULL;
    return qosa_mutex_create(mutex) == QOSA_OK ? 0 : PSA_ERROR_INSUFFICIENT_MEMORY;
}

static void mutex_destroy(mbedtls_platform_mutex_t *mutex)
{
    if (*mutex != NULL) {
        qosa_mutex_delete(*mutex);
        *mutex = NULL;
    }
}

static int mutex_lock(mbedtls_platform_mutex_t *mutex)
{
    return qosa_mutex_lock(*mutex, QOSA_WAIT_FOREVER) == QOSA_OK ? 0 : PSA_ERROR_BAD_STATE;
}

static int mutex_unlock(mbedtls_platform_mutex_t *mutex)
{
    return qosa_mutex_unlock(*mutex) == QOSA_OK ? 0 : PSA_ERROR_BAD_STATE;
}

static int cond_init(mbedtls_platform_condition_variable_t *cond)
{
    cond->head = NULL;
    return mutex_init(&cond->lock);
}

static void cond_destroy(mbedtls_platform_condition_variable_t *cond)
{
    mutex_destroy(&cond->lock);
}

static int wake_waiters(mbedtls_platform_condition_variable_t *cond, int all)
{
    int status = mutex_lock(&cond->lock);
    if (status != 0) {
        return status;
    }
    while (cond->head != NULL) {
        struct qth_waiter *waiter = cond->head;
        if (qosa_sem_release(waiter->sem) != QOSA_OK) {
            status = PSA_ERROR_BAD_STATE;
            break;
        }
        cond->head = waiter->next;
        if (!all) {
            break;
        }
    }
    mutex_unlock(&cond->lock);
    return status;
}

static int cond_signal(mbedtls_platform_condition_variable_t *cond)
{
    return wake_waiters(cond, 0);
}

static int cond_broadcast(mbedtls_platform_condition_variable_t *cond)
{
    return wake_waiters(cond, 1);
}

static int cond_wait(mbedtls_platform_condition_variable_t *cond, mbedtls_platform_mutex_t *external)
{
    struct qth_waiter waiter = {0};
    int status;
    if (qosa_sem_create(&waiter.sem, 0) != QOSA_OK) {
        return PSA_ERROR_INSUFFICIENT_MEMORY;
    }
    status = mutex_lock(&cond->lock);
    if (status == 0) {
        waiter.next = cond->head;
        cond->head = &waiter;
        status = mutex_unlock(external);
        if (status != 0) {
            cond->head = waiter.next;
        }
        mutex_unlock(&cond->lock);
        if (status == 0) {
            int waited = qosa_sem_wait(waiter.sem, QOSA_WAIT_FOREVER);
            /* Wait for the signaller to finish with this stack entry. */
            mutex_lock(&cond->lock);
            if (waited != QOSA_OK) {
                struct qth_waiter **p = &cond->head;
                while (*p != NULL && *p != &waiter) {
                    p = &(*p)->next;
                }
                if (*p != NULL) {
                    *p = waiter.next;
                }
                status = PSA_ERROR_BAD_STATE;
            }
            mutex_unlock(&cond->lock);
            if (mutex_lock(external) != 0) {
                status = PSA_ERROR_BAD_STATE;
            }
        }
    }
    qosa_sem_delete(waiter.sem);
    return status;
}

int qth_tls_init_locks(void)
{
    enum { COLD, INSTALLING, READY };
    static int state;
    for (;;) {
        qosa_enter_critical();
        if (state == READY) {
            qosa_exit_critical();
            return 0;
        }
        if (state == COLD) {
            state = INSTALLING;
            qosa_exit_critical();
            break;
        }
        qosa_exit_critical();
        qosa_task_sleep_ms(1);
    }
    mbedtls_threading_set_alt(mutex_init, mutex_destroy, mutex_lock, mutex_unlock,
                              cond_init, cond_destroy, cond_signal, cond_broadcast, cond_wait);
    /* Initialization of the three global PSA locks is checked by the SDK.
     * Publish the port only after all mutexes are usable. */
    const int ok = mbedtls_threading_key_slot_mutex.MBEDTLS_PRIVATE(initialized) &&
                   mbedtls_threading_psa_globaldata_mutex.MBEDTLS_PRIVATE(initialized) &&
                   mbedtls_threading_psa_rngdata_mutex.MBEDTLS_PRIVATE(initialized);
    if (!ok) {
        mbedtls_threading_free_alt();
    }
    qosa_enter_critical();
    state = ok ? READY : COLD;
    qosa_exit_critical();
    return ok ? 0 : PSA_ERROR_INSUFFICIENT_MEMORY;
}

int qth_tls_crypto_ready(void)
{
    int ret = qth_tls_init_locks();
    return ret == 0 ? psa_crypto_init() : ret;
}
