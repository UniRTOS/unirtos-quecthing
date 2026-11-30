# UniRTOS QuecThing 组件

中文 | [English](README.md)

本组件供搭载移远 EG800ZCN_LG 的 UniRTOS 应用通过 MQTT 和 TLS 接入移远物联网平台。[配套 Demo](https://github.com/UniRTOS/unirtos-quecthing-demo) 演示设备连接、物模型上报和 GNSS 数据上报。

## 接入应用

将组件和 Demo 克隆到同一个父目录，按 [Demo 的 Windows 编译说明](https://github.com/UniRTOS/unirtos-quecthing-demo/blob/main/README.zh.md) 准备 SDK 并配置云端产品。

接入自己的应用时，按 Demo 的 `env_config.json` 声明 SDK 和组件依赖，在应用的 CMake 中链接组件。

```cmake
target_link_libraries(${target} PRIVATE unirtos-quecthing)
```

业务代码包含 `Ql_iotApi.h` 后即可调用接口。在已准备好的应用目录执行以下命令。

```powershell
unirtos-cli env-setup
unirtos-cli build
```

## 目录说明

| 路径 | 用途 |
| --- | --- |
| `include/` | 提供应用使用的 QuecThing 公开头文件。 |
| `prebuilt/EG800ZCN_LG/` | CMake 会自动链接此目录下的 QuecThing 库。 |
| `tls/` | 为 QuecThing 连接提供 TLS 和 socket 支持。 |
| `examples/` | 提供接口调用示例。可直接构建的板端应用在配套 Demo 仓库中。 |
