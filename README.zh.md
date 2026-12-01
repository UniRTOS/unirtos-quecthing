# UniRTOS QuecThing 组件

中文 | [English](README.md)

用于 EG800ZCN_LG 的 UniRTOS 应用接入移远物联网平台。

## 使用方法

直接运行示例，请按 [Demo 使用说明](https://github.com/UniRTOS/unirtos-quecthing-demo/blob/main/README.zh.md) 操作。

接入自己的应用时，参考 Demo 的 `env_config.json` 配置 SDK 和组件依赖，然后在应用的 `CMakeLists.txt` 中链接组件。

```cmake
target_link_libraries(${target} PRIVATE unirtos-quecthing)
```

业务代码包含以下头文件，接口调用示例见 `examples/`。

```c
#include "Ql_iotApi.h"
```

按 Demo 说明完成环境准备后，在应用目录编译。

```powershell
unirtos-cli build
```
