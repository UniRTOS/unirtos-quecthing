# UniRTOS QuecThing

English | [中文](README.zh.md)

This component connects UniRTOS applications on the Quectel EG800ZCN_LG to QuecThing over MQTT with TLS. The [companion demo](https://github.com/UniRTOS/unirtos-quecthing-demo) shows how to connect a device, report properties and send GNSS data.

## Use the component

Clone the component and demo side by side. Follow the [demo setup instructions](https://github.com/UniRTOS/unirtos-quecthing-demo#build-on-windows) to prepare the SDK and configure your cloud product.

For your own application, use the SDK and component dependency entries from the demo's `env_config.json`. Link the component to your application target in CMake.

```cmake
target_link_libraries(${target} PRIVATE unirtos-quecthing)
```

Include `Ql_iotApi.h` to call the API. Run the following commands in the prepared application directory.

```powershell
unirtos-cli env-setup
unirtos-cli build
```

## Repository layout

| Path | Purpose |
| --- | --- |
| `include/` | Public QuecThing headers for applications. |
| `prebuilt/EG800ZCN_LG/` | CMake links the QuecThing library for this module automatically. |
| `tls/` | TLS and socket support for the connection to QuecThing. |
| `examples/` | Reference C code for using the QuecThing API. The runnable board application is in the companion demo. |
