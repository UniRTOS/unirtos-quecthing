/* The P4 public SSL close first calls its socket HAL, then TLS close-notify
 * and net_free. Delay just that first close so the alert can be sent and a
 * reused lwIP descriptor cannot be closed a second time. Other tasks, other
 * sockets and connection-failure cleanup retain their normal behavior. */
#include "qosa_sys.h"
#include "lwip/sockets.h"

struct close_scope {
    int fd;
    qosa_task_t task;
    int deferred;
    int closed;
    struct close_scope *next;
};

static struct close_scope *active;
void __real_Quos_connectSslClose(int fd);
int __real_lwip_close(int fd);

static int record_close(int fd, int from_network_backend)
{
    int matched = 0;
    qosa_task_t task = NULL;
    if (qosa_task_get_current_ref(&task) != QOSA_OK) {
        task = NULL;
    }
    qosa_enter_critical();
    for (struct close_scope *p = active; p != NULL; p = p->next) {
        if (p->fd == fd && p->task == task) {
            if (from_network_backend) {
                p->closed = 1;
            } else {
                p->deferred = 1;
            }
            matched = 1;
            break;
        }
    }
    qosa_exit_critical();
    return matched;
}

/* The P4 HAL and SDK socket object are bound separately at the private link. */
int qth_p4_lwip_close(int fd)
{
    return record_close(fd, 0) ? 0 : __real_lwip_close(fd);
}

int qth_sdk_lwip_close(int fd)
{
    (void)record_close(fd, 1);
    return __real_lwip_close(fd);
}

void __wrap_Quos_connectSslClose(int fd)
{
    struct close_scope scope = {.fd = fd};
    if (qosa_task_get_current_ref(&scope.task) != QOSA_OK) {
        scope.task = NULL;
    }
    qosa_enter_critical();
    scope.next = active;
    active = &scope;
    qosa_exit_critical();

    __real_Quos_connectSslClose(fd);

    qosa_enter_critical();
    struct close_scope **p = &active;
    while (*p != &scope) {
        p = &(*p)->next;
    }
    *p = scope.next;
    qosa_exit_critical();
    if (scope.deferred && !scope.closed) {
        (void)__real_lwip_close(fd);
    }
}
