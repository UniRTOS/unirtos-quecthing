# UniRTOS QuecThing 组件

中文 | [English](README.md)

## 项目介绍

本组件为 EG800ZCN_LG 的 UniRTOS 应用提供移远物联网平台接入能力，包括设备认证、云端连接、物模型上报、云端下行和定位上报。仓库包含 QuecThing API 头文件、预编译 SDK 库及 TLS 适配代码。

组件通过应用工程的 `env_config.json` 声明，由 CLI 下载并参与应用构建。下面先说明如何接入自己的应用；需要完整的模拟温湿度、光照、云端控制和板载 GNSS 示例时，再运行配套 Demo。

## 接入自己的应用

### 1. 声明依赖并初始化环境

打开应用根目录的 `env_config.json`，确认目标型号为 `EG800ZCN_LG`，配置 SDK 1.0.7，并在 `libraries.list` 中加入下面的组件。保留应用原有的 `build` 等配置及其他依赖。

```json
{
  "sdk": {
    "version": "1.0.7"
  },
  "libraries": {
    "list": [
      {
        "name": "unirtos-quecthing",
        "version": "0.1.0"
      }
    ]
  }
}
```

保存后，在应用目录执行 `unirtos-cli env-setup`。CLI 会准备 SDK 和组件，无需手动复制库或头文件。

### 2. 在应用的 CMake 中链接组件

使用 UniRTOS CLI 1.0.20 的 `unirtos-cli new <工程名>` 创建的新工程，模板会自动链接 `env_config.json` 中声明的组件，保留生成的 `CMakeLists.txt` 即可。配套 Demo 也已配置链接，无需重复添加。

如果已有工程使用自定义 CMake，且没有自动链接外部组件，在应用根目录的 `CMakeLists.txt` 中，找到创建应用目标的 `add_library(...)`，在后面添加 `target_link_libraries(...)`。例如，现有目标名为 `my_app`，源码为 `src/app_main.c`：

```cmake
add_library(my_app STATIC src/app_main.c)
target_link_libraries(my_app PRIVATE unirtos-quecthing)
```

已有第一行时，只添加第二行。`my_app` 要与现有 `add_library` 的目标名一致；如果现有目标写成 `${target}`，第二行也写 `${target}`。`PRIVATE` 表示当前应用使用这项依赖，`unirtos-quecthing` 是组件的固定名称。

### 3. 在业务代码中调用 API

在需要使用 QuecThing 接口的 C 文件开头加入：

```c
#include "Ql_iotApi.h"
```

下面按使用顺序列出主要接口，完整参数和返回值见 [include/Ql_iotApi.h](include/Ql_iotApi.h)。

| 操作 | 主要接口 | 配套 Demo 中的位置 |
| --- | --- | --- |
| 初始化、注册回调、设置 PK/PS 与接入点、请求连云 | `Ql_iotInit`、`Ql_iotConfigSetEventCB`、`Ql_iotConfigSetProductinfo`、`Ql_iotConfigSetServer`、`Ql_iotConfigSetConnmode` | `src/quecthing_app.c` 的 `qth_start_cloud()` |
| 按物模型 ID 组包并上报属性 | `Ql_iotTtlvIdAdd*`、`Ql_iotCmdBusPhymodelReport`、`Ql_iotTtlvFree` | `qth_add_properties()`、`qth_send_properties()` |
| 处理云端写入和查询、回传查询结果 | `Ql_iotTtlvIdGet*`、`Ql_iotCmdBusPhymodelAck` | `qth_event_callback()`、`qth_send_properties()` |
| 上报外部 GNSS 的 NMEA 数据 | `Ql_iotCmdBusLocReportOutside_ex` | `qth_send_location()` |

上述函数位于 Demo 的 `src/quecthing_app.c`。产品参数在 Demo 的 `config/quecthing_config.h` 中填写。组件的 `include/qhal_sdk_config.h` 声明 SDK 功能开关，运行 Demo 时无需在这个头文件填写产品凭据。

完成接入后，在自己的应用目录执行 `unirtos-cli build`。如果调整了 SDK 或组件版本，先重新执行 `unirtos-cli env-setup`，再执行 `unirtos-cli clean` 和 `unirtos-cli build`。

## 运行配套 Demo

按 [UniRTOS 快速上手](https://www.quectel.com.cn/unirtos/docs?docs_page=%E5%BF%AB%E9%80%9F%E4%B8%8A%E6%89%8B/%E5%BF%AB%E9%80%9F%E4%B8%8A%E6%89%8B.html) 安装开发环境。在存放工程的文件夹打开 PowerShell，执行：

```powershell
unirtos-cli new -r unirtos-quecthing-demo -v 0.1.0
cd unirtos-quecthing-demo-0.1.0
unirtos-cli env-setup
```

CLI 会根据 Demo 的 `env_config.json` 下载 SDK 1.0.7 和本组件 0.1.0。组件默认位于 `C:\Users\<用户名>\.unirtos\libraries\unirtos-quecthing\v0.1.0`。

打开 Demo 的 `config/quecthing_config.h`，填写产品的 PK、PS；将 `config/eg800z_sensor.json` 导入并发布到对应云端产品。随后在 Demo 目录执行：

```powershell
unirtos-cli build
```

固件位于 `qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg`。硬件连接、云端创建产品和烧录验证见 [Demo 中文说明](https://github.com/UniRTOS/unirtos-quecthing-demo/blob/main/README.zh.md)。直接运行或修改 Demo 时，组件依赖和 CMake 链接已经配置好，无需再添加。

## 工程目录

```text
unirtos-quecthing/
├─ include/                         # API 声明、数据类型和 SDK 功能开关
├─ prebuilt/EG800ZCN_LG/libqth_sdk.a # QuecThing 预编译 SDK 库
├─ tls/                             # TLS 和网络适配源码
├─ examples/                        # API 调用参考，不参与默认组件构建
├─ CMakeLists.txt                   # 导出组件目标并接入 TLS 适配
├─ version.txt                     # 组件版本
└─ LICENSE.txt                     # 许可说明
```

`examples/Ql_iotMain.c` 展示通用 API 调用，`examples/example_qthsdk.c` 展示任务启动方式。EG800ZCN_LG 的完整上板流程以配套 Demo 为准；自己的应用已有入口时，无需同时加入这两个参考文件。

## 许可证

本仓库的 UniRTOS 集成源码、示例和文档使用 Apache License 2.0，见 [LICENSE.txt](LICENSE.txt)。`include/` 中的 SDK 头文件、`prebuilt/` 中的 SDK 库，以及 SDK 提供的第三方依赖沿用各自的许可条款。
