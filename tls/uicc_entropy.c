/* Collect UICC GET CHALLENGE output using the SDK SIM service. Some modems
 * forbid the command on the basic channel. In that case select the USIM on
 * a logical channel and send the same command through that channel. */
#include "qosa_sim.h"
#include "qosa_sys.h"
#include "qosa_log.h"
#include <stdint.h>
#include <string.h>

#define QOS_LOG_TAG LOG_TAG_DEMO
#define CHALLENGE_BYTES 32U
#define POLL_MS 10U
#define WAIT_MS 5000U
#define WRONG_LENGTH (-2)
#define BUSY (-3)

static qosa_sim_dfname_t usim = {7, {0xa0, 0x00, 0x00, 0x00, 0x87, 0x10, 0x02}};
static struct {
    uintptr_t next, active;
    int done, result;
    unsigned char bytes[CHALLENGE_BYTES];
} request;

static uintptr_t reserve(void)
{
    for (unsigned elapsed = 0; elapsed < WAIT_MS; elapsed += POLL_MS) {
        qosa_enter_critical();
        if (!request.active) {
            if (!++request.next) ++request.next;
            uintptr_t id = request.active = request.next;
            request.done = 0;
            request.result = -1;
            qosa_exit_critical();
            return id;
        }
        qosa_exit_critical();
        qosa_task_sleep_ms(POLL_MS);
    }
    return 0;
}

static int finish(void *token, int result, const unsigned char *bytes)
{
    int accepted = 0;
    qosa_enter_critical();
    if (request.active == (uintptr_t)token && !request.done) {
        if (bytes && result > 0) memcpy(request.bytes, bytes, (size_t)result);
        request.result = result;
        request.done = 1;
        accepted = 1;
    }
    qosa_exit_critical();
    return accepted;
}

static int wait_result(uintptr_t id, int immediate, unsigned char *out, size_t remaining)
{
    int result = -1;
    for (unsigned elapsed = 0;; elapsed += POLL_MS) {
        qosa_enter_critical();
        if (request.done || immediate != QOSA_SIM_ERR_OK || elapsed >= WAIT_MS) {
            if (request.done) {
                result = request.result;
                if (out && result > 0) {
                    size_t n = (size_t)result < remaining ? (size_t)result : remaining;
                    memcpy(out, request.bytes, n);
                    result = (int)n;
                }
            }
            memset(request.bytes, 0, sizeof(request.bytes));
            if (request.active == id) request.active = 0;
            qosa_exit_critical();
            return result;
        }
        qosa_exit_critical();
        qosa_task_sleep_ms(POLL_MS);
    }
}

static void closed(void *token, void *response)
{
    (void)token;
    qosa_sim_general_cnf_t *reply = response;
    if (!reply || reply->err_code)
        QLOGW("[qth-entropy] logical channel close failed");
}

static void close_channel(unsigned channel)
{
    if (qosa_sim_close_logical_channel(0, channel, closed, NULL) != QOSA_SIM_ERR_OK)
        QLOGW("[qth-entropy] logical channel close request rejected");
}

static void opened(void *token, void *response)
{
    qosa_sim_open_logical_channel_cnf_t *reply = response;
    int channel = reply && !reply->err_code && reply->channel_session > 0 &&
                  reply->channel_session <= 19 ? (int)reply->channel_session : -1;
    if (channel < 0)
        QLOGW("[qth-entropy] logical open err=%ld", reply ? (long)reply->err_code : -1L);
    if (!finish(token, channel, NULL) && channel > 0) close_channel((unsigned)channel);
}

static void apdu_result(void *token, long err, const unsigned char *data, size_t len)
{
    int n = -1;
    if (!err && data && len >= 2 && len <= CHALLENGE_BYTES + 2) {
        unsigned sw = ((unsigned)data[len - 2] << 8) | data[len - 1];
        if (sw == 0x9000 && len > 2) n = (int)len - 2;
        else if ((sw >> 8) == 0x6c || sw == 0x6700) n = WRONG_LENGTH;
        if (n < 0) QLOGW("[qth-entropy] GET CHALLENGE sw=%04x", sw);
    } else {
        QLOGW("[qth-entropy] GET CHALLENGE err=%ld length=%lu", err, (unsigned long)len);
    }
    finish(token, n, data);
}

static void basic_ready(void *token, void *response)
{
    qosa_sim_generic_access_cnf_t *reply = response;
    if (reply) apdu_result(token, reply->err_code, reply->data, reply->data_len);
    else finish(token, -1, NULL);
}

static void logical_ready(void *token, void *response)
{
    qosa_sim_generic_logical_channel_access_cnf_t *reply = response;
    if (reply) apdu_result(token, reply->err_code, reply->data, reply->data_len);
    else finish(token, -1, NULL);
}

static int challenge(unsigned channel, unsigned char *out, size_t remaining, unsigned char le)
{
    uintptr_t id = reserve();
    if (!id) return BUSY;
    /* The SDK puts session_id in the logical-channel CMI request. */
    unsigned char cmd[] = {0x00, 0x84, 0x00, 0x00, le};
    int rc = channel ? qosa_sim_generic_logical_channel_access(0, channel, cmd, sizeof(cmd),
                                                                logical_ready, (void *)id)
                     : qosa_sim_generic_access(0, cmd, sizeof(cmd), basic_ready, (void *)id);
    return wait_result(id, rc, out, remaining);
}

int qth_tls_read_entropy(unsigned char *out, size_t length)
{
    unsigned channel = 0;
    unsigned char le = CHALLENGE_BYTES;
    int rc = 0;
    while (length) {
        int n = challenge(channel, out, length, le);
        if (n > 0) {
            out += n;
            length -= (size_t)n;
        } else if (n == WRONG_LENGTH && le > 8) {
            le = 8;
        } else if (!channel && n != BUSY) {
            uintptr_t id = reserve();
            if (!id) { rc = -1; break; }
            int status = qosa_sim_open_logical_channel(0, &usim, opened, (void *)id);
            int opened_channel = wait_result(id, status, NULL, 0);
            if (opened_channel <= 0) { rc = -1; break; }
            channel = (unsigned)opened_channel;
            le = 8;
        } else {
            rc = -1;
            break;
        }
    }
    if (channel) close_channel(channel);
    return rc;
}
