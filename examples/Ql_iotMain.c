/*************************************************************************
 * @version: V1.0.0
 * @date:
 * @brief:
 * @hardware: 任何ANSI-C平台
 * @other:
 ***************************************************************************/
#define __QTH_OPENAPI__
#include "qosa_sys.h"
#include "qosa_def.h"
#include "qosa_log.h"
#if defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC)
#include "include/Ql_iotApi.h"
#else
#include "Ql_iotApi.h"
#endif
#define QTH_DEMO_DEFAULT_MQTT_URL "mqtts://iot-south.quectelcn.com:8883"
#ifndef QIOT_MQTT_REGISTER_URL
#define QIOT_MQTT_REGISTER_URL QTH_DEMO_DEFAULT_MQTT_URL
#endif
#ifndef QIOT_MQTT_PRODUCT_KEY
#define QIOT_MQTT_PRODUCT_KEY ""
#endif
#ifndef QIOT_MQTT_PRODUCT_SECRET
#define QIOT_MQTT_PRODUCT_SECRET ""
#endif
#ifndef QTH_DEMO_ENABLE_OTA
#define QTH_DEMO_ENABLE_OTA 0
#endif
#define QIOT_MCU_COMPONENT_NO "MCU"
#define QIOT_MCU_VERSION "1"

#if defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC)
#define QOS_LOG_TAG LOG_TAG_DEMO
#define  QTHING_IOT_PRODUCT_KEY     "p11v5a"//"p11vru"
#define  QTHING_IOT_PRODUCT_SECRET   "Mm9jeVBVR2xyOGU1"//"dFZCakttTVpZSWFE"
// #if defined(QTHING_IOT_PRODUCT_KEY) != defined(QTHING_IOT_PRODUCT_SECRET)
// #error "Define both QTHING_IOT_PRODUCT_KEY and QTHING_IOT_PRODUCT_SECRET"
// #endif


#ifndef QTHING_IOT_USE_PLAIN_MQTT
#define QTHING_IOT_USE_PLAIN_MQTT 1
#endif


static void qthing_iot_event_cb(Qth_devEvent_e event, oprt_ret result)
{
    switch (event)
    {
    case QTH_DEV_EVENT_WIFI_CONFIG:
        QLOGI("QThing Wi-Fi provisioning event: %d\n", result);
        break;
    case QTH_DEV_EVENT_WIFI_CONNECT:
        if (result == OPRT_OK)
        {
            QLOGI("QThing Wi-Fi connected\n");
        }
        else
        {
            QLOGE("QThing Wi-Fi connection failed: %d\n", result);
        }
        break;
    case QTH_DEV_EVENT_DMP_CONNECT:
        if (result == OPRT_OK)
        {
            QLOGI("QThing IoT cloud online\n");
        }
        else
        {
            QLOGE("QThing IoT cloud connection error: %d\n", result);
        }
        break;
    default:
        break;
    }
}

#else
/**************************************************************************
 * @brief 物模型数据遍历
 * @param []
 * @retval
 ***************************************************************************/
void Ql_iotTtlvHandle(const void *ttlvHead)
{
    quint32_t count = Ql_iotTtlvCountGet(ttlvHead);
    quint32_t i;
    for (i = 0; i < count; i++)
    {
        uint16_t id;
        QIot_dpDataType_e type;
        void *node = Ql_iotTtlvNodeGet(ttlvHead, i, &id, &type);
        if (node)
        {
            switch (type)
            {
            case QIOT_DPDATA_TYPE_BOOL:
            {
                qbool value;
                Ql_iotTtlvNodeGetBool(node, &value);
                printf("model(bool) id:%d data:%s\r\n", id, value ? "TRUE" : "FALSE");
                break;
            }
            case QIOT_DPDATA_TYPE_INT:
            {
                qint64_t num;
                Ql_iotTtlvNodeGetInt(node, &num);
                printf("model(int) id:%d data:%lld\r\n", id, (long long)num);
                break;
            }
            case QIOT_DPDATA_TYPE_FLOAT:
            {
                double num;
                Ql_iotTtlvNodeGetFloat(node, &num);
                printf("model(float) id:%d data:%lg\r\n", id, num);
                break;
            }
            case QIOT_DPDATA_TYPE_TEXT:
            {
                char *value = Ql_iotTtlvNodeGetString(node);
                printf("model(text) id:%d data:%s\r\n", id, value);
                break;
            }
            case QIOT_DPDATA_TYPE_RAW:
            {
                quint32_t j = 0;
                quint8_t *payload = NULL;
                quint32_t nodeLen = Ql_iotTtlvNodeGetRaw(node, &payload);
                printf("model(raw) id:%d nodeLen:%d\r\n", id, nodeLen);
                for (; j < nodeLen; j++)
                {
                    printf("%02X ", payload[j]);
                }
                printf("\r\n");
                break;
            }
            case QIOT_DPDATA_TYPE_STRUCT:
                Ql_iotTtlvHandle(Ql_iotTtlvNodeGetStruct(node));
                break;
            default:
                break;
            }
        }
    }
}

/**************************************************************************
 * @brief 事件处理回调
 * @param []
 * @retval
 ***************************************************************************/
void Ql_iotEventCB(quint32_t event, qint32_t errcode, const void *value, quint32_t valLen)
{
    UNUSED(value);
    printf("event[%d] errcode[%d] valLen[%d]\r\n", event, errcode, valLen);
    switch (event)
    {
    /* 引导认证操作 */
    case QIOT_ATEVENT_TYPE_AUTH:
        printf("auth event,code:%d\r\n", errcode);
        break;
    /* 接入操作 */
    case QIOT_ATEVENT_TYPE_CONN:
        printf("connect event,code:%d\r\n", errcode);
        break;
    /* 订阅操作 */
    case QIOT_ATEVENT_TYPE_SUBCRIBE:
    {
        printf("subcribe event,code:%d\r\n", errcode);
        if (errcode != QIOT_SUBCRIBE_SUCC)
        {
            break;
        }
        /* 上报设备状态和模组信息 */
        Ql_iotCmdSysStatusReport(NULL, 0);
        Ql_iotCmdSysDevInfoReport(NULL, 0);

#if (1 == QTH_ENABLE_LOCIN)
        /* 发送内部定位数据 */
        void *titleTtlv = NULL;
        Ql_iotTtlvIdAddString(&titleTtlv, 0, "LBS");
        Ql_iotCmdBusLocReportInside(titleTtlv);
        Ql_iotTtlvFree(&titleTtlv);
#endif/*QTH_ENABLE_LOCIN */
#if (1 == QTH_DEMO_ENABLE_OTA) && (1 == QTH_ENABLE_OTA)
        /* ota 请求*/
        Ql_iotCmdOtaRequest(0);
#endif/*QTH_ENABLE_OTA */
        break;
    }
    /* 发送数据操作 */
    case QIOT_ATEVENT_TYPE_SEND:
        printf("data send event,code:%d\r\n", errcode);
#if (1 == QTH_ENABLE_NTP_REQ)
        if (QIOT_SEND_SUCC_NTP == errcode)
        {
            printf("netwoekTime info:%s\r\n", (char *)value);
        }
#endif/*QTH_ENABLE_NTP_REQ */
        break;
    /* 接收数据操作 */
    case QIOT_ATEVENT_TYPE_RECV:
        printf("data recv event,code:%d\r\n", errcode);
        /* 收到透传数据 */
#if (1 == QTH_ENABLE_PASSTRANS)
        if (QIOT_RECV_SUCC_TRANS == errcode)
        {
            printf("pass data:%.*s\r\n", valLen, (char *)value);
            /* 测试，把收到的透传数据回传到平台 */
            Ql_iotCmdBusPassTransSend(0, (unsigned char *)value, valLen);
        }
#endif
#if (1 == QTH_ENABLE_TSL)
        /* 收到物模型下发数据 */
        if (QIOT_RECV_SUCC_PHYMODEL_RECV == errcode)
        {
            /* 测试，把收到的物模型数据回传到平台 */
            Ql_iotCmdBusPhymodelReport(0, value);
            /* 物模型数据解析 */
            Ql_iotTtlvHandle(value);
        }
        else 
        if (QIOT_RECV_SUCC_PHYMODEL_SERVER == errcode)
        {
            QIot_tsl_t *tslInstance = (QIot_tsl_t *)value;
            Ql_iotTtlvHandle(tslInstance->ttlvHead);
            /* example rsp*/
            qint64_t num = 0;
            qbool flag;
            void *service = Ql_iotTtlvIdGetStruct(tslInstance->ttlvHead, 5);
            qbool ret = Ql_iotTtlvIdGetBool(service, 1, &flag) && Ql_iotTtlvIdGetInt(service, 2, &num);
            if (ret)
            {
                void *ttlvHead = NULL;
                void *serviceReport = NULL;
                Ql_iotTtlvIdAddFloat_ex(&serviceReport, 3, 10.25, 2);
                Ql_iotTtlvIdAddString(&serviceReport, 4, "hello");
                Ql_iotTtlvIdAddStruct(&ttlvHead, 5, serviceReport);
                Ql_iotCmdBusPhymodelAck(0, tslInstance->pkgId, ttlvHead);
                Ql_iotTtlvFree(&ttlvHead);
            }
            /* example rsp*/
        }
        /* 收到物模型请求数据 */
        else if (QIOT_RECV_SUCC_PHYMODEL_REQ == errcode && value)
        {
            quint16_t pkgId = *(quint16_t *)value;
            quint16_t *ids = (quint16_t *)((quint8_t *)value + sizeof(quint16_t));
            void *ttlvHead = NULL;
            printf("model read event,pkgid:%d\r\n", pkgId);
            quint32_t i;
            for (i = 0; i < valLen; i++)
            {
                quint16_t modelId = ids[i];
                printf("modelId:%d\r\n", modelId);
                /* id1:bool id2:int id3:string id4:int array id5:string array*/
                switch (modelId)
                {
                case 1:
                    Ql_iotTtlvIdAddBool(&ttlvHead, modelId, TRUE);
                    break;
                case 2:
                    Ql_iotTtlvIdAddInt(&ttlvHead, modelId, 1);
                    break;
                case 3:
                    Ql_iotTtlvIdAddString(&ttlvHead, modelId, "hello world");
                    break;
                case 4:
                {
                    void *ttlvArrayHead = NULL;
                    Ql_iotTtlvIdAddInt(&ttlvArrayHead, 1, 1);
                    Ql_iotTtlvIdAddInt(&ttlvArrayHead, 2, 2);
                    Ql_iotTtlvIdAddInt(&ttlvArrayHead, 3, 3);
                    Ql_iotTtlvIdAddStruct(&ttlvHead, modelId, ttlvArrayHead);
                }
                break;
                case 5:
                {
                    void *ttlvArrayHead = NULL;
                    Ql_iotTtlvIdAddString(&ttlvArrayHead, 1, "hello a");
                    Ql_iotTtlvIdAddString(&ttlvArrayHead, 2, "hello b");
                    Ql_iotTtlvIdAddString(&ttlvArrayHead, 3, "hello c");
                    Ql_iotTtlvIdAddStruct(&ttlvHead, modelId, ttlvArrayHead);
                }
                break;
                default:
                    break;
                }
            }
            Ql_iotCmdBusPhymodelAck(0, pkgId, ttlvHead);
            Ql_iotTtlvFree(&ttlvHead);
        }
#endif/*QTH_ENABLE_TSL */
        break;
    /* 注销操作 */
    case QIOT_ATEVENT_TYPE_LOGOUT:
        printf("logout event,code:%d\r\n", errcode);
        break;
#if (1 == QTH_DEMO_ENABLE_OTA) && (1 == QTH_ENABLE_OTA)
    /* FOTA操作 */
    case QIOT_ATEVENT_TYPE_OTA:
    {
        switch (errcode)
        {
        /* 下发升级任务 */
        case QIOT_OTA_TASK_NOTIFY:
        {
            Ql_iotCmdOtaAction(1);
            break;
        }
        /* 开始下载 */
        case QIOT_OTA_START:
            printf("ota download start\r\n");
            break;
        /* 下载中 */
        case QIOT_OTA_DOWNLOADING:
            printf("ota downloading\r\n");
            break;
        /* 下载完成 */
        case QIOT_OTA_DOWNLOADED:
        {
            Ql_iotCmdOtaAction(3);
            break;
        }
        /* 更新中 */
        case QIOT_OTA_UPDATING:
            printf("ota updating\r\n");
            break;
        /* 更新完成 */
        case QIOT_OTA_UPDATE_OK:
            printf("ota update success\r\n");
            break;
        /* 更新失败 */
        case QIOT_OTA_UPDATE_FAIL:
            printf("ota update fail\r\n");
            break;
        case QIOT_OTA_UPDATE_FLAG:
            if (0 == ((quint32_t *)value)[0])
            {
                printf("mutil devices confirm update\r\n");
            }
            else
                printf("mutil devices refuse update\r\n");
            break;
        default:
            break;
        }
        break;
    }
#endif/*QTH_ENABLE_OTA */
    /* 平台事件 */
    case QIOT_ATEVENT_TYPE_SERVER:
        printf("server event,code:%d\r\n", errcode);
        switch (errcode)
        {
        case QIOT_LOGOUT_SUCC:
            printf("logout success\r\n");
            break;
        case QIOT_USER_APP_UNLINK:
            printf("user app unlink\r\n");
            break;
        default:
            break;
        }
        break;
    default:
        break;
    }
}
#if (1 == QTH_ENABLE_GATEWAY)
/**************************************************************************
 * @brief 事件处理回调
 * @param []
 * @retval
 ***************************************************************************/
void Ql_iotSubEventCB(quint32_t event, qint32_t errcode, const char *subPk, const char *subDk, const void *value, quint32_t valLen)
{
    printf("subPk[%s] subDk[%s] event[%d] valLen[%d]\r\n", subPk, subDk, event, valLen);
    switch (event)
    {
    /* 引导认证操作 */
    case QIOT_ATEVENT_TYPE_AUTH:
        printf("auth event,code:%d\r\n", errcode);
        break;
    /* 接入操作 */
    case QIOT_ATEVENT_TYPE_CONN:
        printf("connect event,code:%d\r\n", errcode);
        break;
    /* 订阅操作 */
    case QIOT_ATEVENT_TYPE_SUBCRIBE:
    {
        printf("subcribe event,code:%d\r\n", errcode);
        break;
    }
    /* 发送数据操作 */
    case QIOT_ATEVENT_TYPE_SEND:
        printf("data send event,code:%d\r\n", errcode);
#if (1 == QTH_ENABLE_NTP_REQ)
        if (QIOT_SEND_SUCC_NTP == errcode)
        {
            printf("netwoekTime info:%s\r\n", (char *)value);
        }
#endif/*QTH_ENABLE_NTP_REQ */
        break;
    /* 接收数据操作 */
    case QIOT_ATEVENT_TYPE_RECV:
        printf("data recv event,code:%d\r\n", errcode);
        /* 收到透传数据 */
#if (1 == QTH_ENABLE_PASSTRANS)
        if (QIOT_RECV_SUCC_TRANS == errcode)
        {
            printf("pass data:%.*s\r\n", valLen, (char *)value);
        }
#endif/*QTH_ENABLE_PASSTRANS */
#if (1 == QTH_ENABLE_TSL)
        /* 收到物模型下发数据 */
        else if (QIOT_RECV_SUCC_PHYMODEL_RECV == errcode)
        {
            Ql_iotTtlvHandle(value);
        }
        else if (QIOT_RECV_SUCC_PHYMODEL_SERVER == errcode)
        {
            QIot_tsl_t *tslInstance = (QIot_tsl_t *)value;
            Ql_iotTtlvHandle(tslInstance->ttlvHead);
            /* example rsp*/
            qint64_t num = 0;
            qbool flag;
            void *service = Ql_iotTtlvIdGetStruct(tslInstance->ttlvHead, 5);
            qbool ret = Ql_iotTtlvIdGetBool(service, 1, &flag) && Ql_iotTtlvIdGetInt(service, 2, &num);
            if (ret)
            {
                void *ttlvHead = NULL;
                void *serviceReport = NULL;
                Ql_iotTtlvIdAddFloat_ex(&serviceReport, 3, 10.25, 2);
                Ql_iotTtlvIdAddString(&serviceReport, 4, "hello");
                Ql_iotTtlvIdAddStruct(&ttlvHead, 5, serviceReport);
                Ql_iotCmdBusPhymodelAck(0, tslInstance->pkgId, ttlvHead);
                Ql_iotTtlvFree(&ttlvHead);
            }
            /* example rsp*/
        }
        /* 收到物模型请求数据 */
        else if (QIOT_RECV_SUCC_PHYMODEL_REQ == errcode && value)
        {
            quint16_t pkgId = *(quint16_t *)value;
            quint16_t *ids = (quint16_t *)((quint8_t *)value + sizeof(quint16_t));
            void *ttlvHead = NULL;
            printf("model read event,pkgid:%d\r\n", pkgId);
            quint32_t i;
            for (i = 0; i < valLen; i++)
            {
                quint16_t modelId = ids[i];
                printf("modelId:%d\r\n", modelId);
                /* id1:bool id2:int id3:string id4:int array id5:string array*/
                switch (modelId)
                {
                case 1:
                    Ql_iotTtlvIdAddBool(&ttlvHead, modelId, TRUE);
                    break;
                case 2:
                    Ql_iotTtlvIdAddInt(&ttlvHead, modelId, 1);
                    break;
                case 3:
                    Ql_iotTtlvIdAddString(&ttlvHead, modelId, "hello world");
                    break;
                case 4:
                {
                    void *ttlvArrayHead = NULL;
                    Ql_iotTtlvIdAddInt(&ttlvArrayHead, 1, 1);
                    Ql_iotTtlvIdAddInt(&ttlvArrayHead, 2, 2);
                    Ql_iotTtlvIdAddInt(&ttlvArrayHead, 3, 3);
                    Ql_iotTtlvIdAddStruct(&ttlvHead, modelId, ttlvArrayHead);
                }
                break;
                case 5:
                {
                    void *ttlvArrayHead = NULL;
                    Ql_iotTtlvIdAddString(&ttlvArrayHead, 1, "hello a");
                    Ql_iotTtlvIdAddString(&ttlvArrayHead, 2, "hello b");
                    Ql_iotTtlvIdAddString(&ttlvArrayHead, 3, "hello c");
                    Ql_iotTtlvIdAddStruct(&ttlvHead, modelId, ttlvArrayHead);
                }
                break;
                default:
                    break;
                }
            }
            Ql_iotSubDevTslAck(subPk, subDk, pkgId, ttlvHead);
            Ql_iotTtlvFree(&ttlvHead);
        }
#endif/*QTH_ENABLE_TSL */
        break;
    /* 注销操作 */
    case QIOT_ATEVENT_TYPE_LOGOUT:
        printf("logout event,code:%d\r\n", errcode);
        break;
    /* 平台事件 */
    case QIOT_ATEVENT_TYPE_SERVER:
        printf("server event,code:%d\r\n", errcode);
        break;
    default:
        break;
    }
}
#endif/*QTH_ENABLE_GATEWAY */

#if (1 == QTH_DEMO_ENABLE_OTA) && (1 == QTH_ENABLE_OTAPLANCB)
static void Ql_iotOtaTaskPlanCB(Qth_otaPlan_t *planInfo, quint16_t count)
{
    quint16_t planIndex;

    if (NULL == planInfo)
    {
        printf("ota task plan is null\r\n");
        return;
    }

    printf("ota task plan count:%d\r\n", count);
    for (planIndex = 0; planIndex < count; planIndex++)
    {
        printf("plan[%d] comp:%s src:%s dst:%s battery:%d signal:%d space:%d\r\n",
               planIndex,
               planInfo[planIndex].componentNo ? planInfo[planIndex].componentNo : "",
               planInfo[planIndex].sourceVersion ? planInfo[planIndex].sourceVersion : "",
               planInfo[planIndex].targetVersion ? planInfo[planIndex].targetVersion : "",
               planInfo[planIndex].batteryLimit,
               planInfo[planIndex].minSignalIntensity,
               planInfo[planIndex].useSpace);
    }
    /* 示例：收到升级计划后直接确认升级 */
    Ql_iotCmdOtaAction(1);
}
#endif/*QTH_ENABLE_OTAPLANCB*/
#endif
/**************************************************************************
 * @brief 程序初始化入口
 * @param []
 * @retval
 ***************************************************************************/
void qthsdk_main(void)
{
    
#if defined(CONFIG_QOSA_BK7258_PLATFORM_FUNC)
    Qth_eventCb_t callbacks = {0};
    oprt_ret ret = Qth_devInit();
    if (ret != OPRT_OK)
    {
        QLOGE("QThing SDK init failed: %d\n", ret);
        return;
    }

    ret = Qth_configSetProductInfo(QTHING_IOT_PRODUCT_KEY, QTHING_IOT_PRODUCT_SECRET);
    if (ret != OPRT_OK)
    {
        QLOGE("QThing product configuration failed: %d\n", ret);
        return;
    }
    callbacks.devEventCb = qthing_iot_event_cb;
    ret = Qth_configSetEventCb(callbacks);
    if (ret != OPRT_OK)
    {
        QLOGE("QThing event registration failed: %d\n", ret);
        return;
    }
#if QTHING_IOT_USE_PLAIN_MQTT
    /* libqthsdk.a was built against mbedtls headers that do not match this platform
       (sizeof(mbedtls_x509_crt) 340 vs 404): the TLS path overruns its heap block. */
    ret = Qth_configSetServer(QTH_DEFAULT_SERVERURL, QTH_DEFAULT_SERVERIP);
    if (ret != OPRT_OK)
    {
        QLOGE("QThing server configuration failed: %d\n", ret);
        return;
    }
#endif
    Qth_configSetWifiInfo("cbq666","12345678", 0);
    ret = Qth_devStart();
    if (ret != OPRT_OK)
    {
        QLOGE("QThing cloud startup failed: %d\n", ret);
    }
#else
    const char *server_url = QIOT_MQTT_REGISTER_URL;
    if (server_url == NULL || server_url[0] == '\0')
    {
        server_url = QTH_DEMO_DEFAULT_MQTT_URL;
    }
    if (QIOT_MQTT_PRODUCT_KEY[0] == '\0' || QIOT_MQTT_PRODUCT_SECRET[0] == '\0')
    {
        printf("QuecThing demo: configure Product Key and Product Secret\r\n");
        return;
    }
    /* 初始化qucsdk */
    if (!Ql_iotInit())
    {
        printf("QuecThing demo: Ql_iotInit failed\r\n");
        return;
    }
    /* 设置软件版本标识 */
    Ql_iotConfigSetAppVersion("app");
    /* 注册事件回调函数 */
    Ql_iotConfigSetEventCB(Ql_iotEventCB);


#if (1 == QTH_ENABLE_GATEWAY)
    Ql_iotConfigSetSubDevEventCB(Ql_iotSubEventCB);
#endif/*QTH_ENABLE_GATEWAY */
#if (1 == QTH_DEMO_ENABLE_OTA) && (1 == QTH_ENABLE_OTAPLANCB)
    Qth_eventCb_t event_cb = {0};
    /* 注册OTA计划回调，注册后升级计划(10700)优先通过该回调上报 */
    event_cb.otaEventCb.planExCb = Ql_iotOtaTaskPlanCB;
    Qth_configSetEventCb(event_cb);
#endif/*QTH_ENABLE_OTAPLANCB */
    /* 配置产品信息*/
    if (!Ql_iotConfigSetProductinfo(QIOT_MQTT_PRODUCT_KEY, QIOT_MQTT_PRODUCT_SECRET))
    {
        printf("QuecThing demo: Ql_iotConfigSetProductinfo failed\r\n");
        return;
    }
    /* 配置服务器信息，可选，默认连接MQTT生产环境服务器 */
    if (!Ql_iotConfigSetServer(QIOT_PPROTOCOL_MQTT, server_url))
    {
        printf("QuecThing demo: Ql_iotConfigSetServer failed\r\n");
        return;
    }
    /* 配置PDP context Id，可选，默认为1 */
    if (!Ql_iotConfigSetPdpContextId(1))
    {
        printf("QuecThing demo: Ql_iotConfigSetPdpContextId failed\r\n");
        return;
    }
    /* 配置lifetime，可选，MQTT默认为120 */
    Ql_iotConfigSetLifetime(120);
    /* 配置外部MCU标识号和版本号，可选，如没有外部MCU则不需要配置 */
    Ql_iotConfigSetMcuVersion(QIOT_MCU_COMPONENT_NO, QIOT_MCU_VERSION);
    /* 启动云平台连接 */
    if (!Ql_iotConfigSetConnmode(QIOT_CONNMODE_REQ))
    {
        printf("QuecThing demo: Ql_iotConfigSetConnmode failed\r\n");
    }
#endif
}
