# UniRTOS QuecThing

English | [中文](README.zh.md)

Connect UniRTOS applications on EG800ZCN_LG to QuecThing.

## Use the component

For a ready-to-build example, follow the [demo instructions](https://github.com/UniRTOS/unirtos-quecthing-demo#build-on-windows).

To add QuecThing to your application, use the SDK and component dependencies from the demo's `env_config.json`, then link the component in your application's `CMakeLists.txt`.

```cmake
target_link_libraries(${target} PRIVATE unirtos-quecthing)
```

Include the API header in your code. The `examples/` directory contains API usage examples.

```c
#include "Ql_iotApi.h"
```

After completing the demo's environment setup, build from your application directory.

```powershell
unirtos-cli build
```
