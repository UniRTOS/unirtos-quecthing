#ifndef _QHAL_SDK_CONFIG_H_
#define _QHAL_SDK_CONFIG_H_

/**************************************** quecthing function switch start *********************************************/
#ifndef QTH_ENABLE_LOCIN
#define QTH_ENABLE_LOCIN 1 /* 设备内置定位功能 */
#endif

#ifndef QTH_ENABLE_BINDCODE
#define QTH_ENABLE_BINDCODE 1 /* 设备绑定功能 */
#endif

#ifndef QTH_ENABLE_DKDS
#define QTH_ENABLE_DKDS 1 /* 本地修改dk ds功能 */
#endif

#ifndef QTH_ENABLE_RST
#define QTH_ENABLE_RST 1 /* 设备重置功能 */
#endif

#ifndef QTH_ENABLE_SESSION
#define QTH_ENABLE_SESSION 1 /* 通信数据协议层加密功能 */
#endif

#ifndef QTH_ENABLE_GATEWAY
#define QTH_ENABLE_GATEWAY 1 /* 网关功能 */
#endif

#if (!defined QTH_ENABLE_MODBUS) && (!defined QTH_ENABLE_AT)
#define QTH_ENABLE_MODBUS 0 /* MODBUS功能 */
#endif

#ifndef QTH_ENABLE_QTH_OTA
#define QTH_ENABLE_QTH_OTA 1 /* FOTA下载服务源，1：Quecthing,0：模组自身 */
#endif

#ifndef QTH_ENABLE_NTP_REQ
#define QTH_ENABLE_NTP_REQ 1 /* NTP功能 */
#endif

#ifndef QTH_ENABLE_ODOS
#define QTH_ENABLE_ODOS 1 /* 一机一密功能 */
#endif

#ifndef QTH_ENABLE_DATACOLL
#define QTH_ENABLE_DATACOLL 0 /* 数采功能 */
#endif

#ifndef QTH_ENABLE_BOOTSTRAP
#define QTH_ENABLE_BOOTSTRAP 1 /* 域名引导功能 */
#endif

#ifndef CONFIG_KERNEL_ENABLE_IPCACHE
#define CONFIG_KERNEL_ENABLE_IPCACHE 1 /* 是否支持DNS IP缓存 */
#endif

#ifndef QTH_ENABLE_ODOC
#define QTH_ENABLE_ODOC 1 /* 一机一证功能 */
#endif

#ifndef QTH_ENABLE_PSK
#define QTH_ENABLE_PSK 0 /* PSK功能 */
#endif

#ifndef QTH_ENABLE_RLOG
#define QTH_ENABLE_RLOG 0 /* 全链路日志功能 */
#endif

#ifndef QTH_ENABLE_TLS_MODE
#define QTH_ENABLE_TLS_MODE 0 /*0-x509 认证 1-psk 认证*/
#endif

#ifndef QHAL_ENABLE_TLS
#define QHAL_ENABLE_TLS 1 /* 平台是否支持TLS */
#endif

#define CONFIG_KERNEL_ENABLE_TLS 1 /* KERNEL是否支持TLS */

#define CONFIG_PATCH_KERNEL_MBEDTLS_CONNECT 1

#ifndef CONFIG_PATCH_KERNEL_MBEDTLS_PARSE_PK
#define CONFIG_PATCH_KERNEL_MBEDTLS_PARSE_PK 1 /* 是否需要对mbedtls_pk_parse_key打补丁 */
#endif

#ifndef QTH_ENABLE_BINDSECRET
#define QTH_ENABLE_BINDSECRET       1 /* 设备绑定密钥功能 */
#endif

#ifndef QTH_ENABLE_NETCAP         
#define QTH_ENABLE_NETCAP           1 /* 设备能力上报功能 */
#endif

#ifndef QTH_WIFI_SCAN_ENABLED
#define QTH_WIFI_SCAN_ENABLED       0 /* WIFI扫描功能 */
#endif

#ifndef QTH_ENABLE_USER_SYNC
#define QTH_ENABLE_USER_SYNC    1
#endif

#define CONFIG_CLOUD_SOTA_WITH_HTTP       1

/**************************************** quecthing function switch end ***********************************************/

/************************************** quecthing base function switch *************************************************/
#define QTH_ENABLE_TSL 1       /* 物模型功能 */
#define QTH_ENABLE_PASSTRANS 1 /* 透传数据功能 */
#define QTH_ENABLE_OTA 1       /* OTA 功能 */
/*******************************************************************************************************************/

#endif /*_QHAL_SDK_CONFIG_H_ */