#include "quec_debug.h"
#include "qosa_datacall.h"
#include "qosa_sys.h"
#include "qosa_log.h"

static qosa_task_t g_quecthing_demo_task = QOSA_NULL;

/*===========================================================================
 *  Macro Definition
 ===========================================================================*/
#define QOS_LOG_TAG LOG_TAG_DEMO

extern void qthsdk_main(void);

void quecthing_demo_process(void *argv)
{
    (void)argv;

    qthsdk_main();
    while (1)
    {
        qosa_task_sleep_sec(1);
    }
}

void quecthing_demo_init(void)
{
    QLOGV("==============quecthing_demo_init task create==============");
    if (g_quecthing_demo_task == QOSA_NULL)
    {
        qosa_task_create(
            &g_quecthing_demo_task,
            4096,
            QOSA_PRIORITY_NORMAL,
            "quecthing_demo",
            quecthing_demo_process,
            QOSA_NULL);
    }
}
