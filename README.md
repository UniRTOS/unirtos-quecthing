# UniRTOS QuecThing Component

English | [中文](README.zh.md)

## Introduction

This component connects UniRTOS applications on EG800ZCN_LG to the Quectel IoT platform. It supports device authentication, cloud connections, property reports, downlink handling and location reports. The repository includes the QuecThing API headers, prebuilt SDK library and TLS adaptation code.

An application project uses this component. For a first run, use the companion [QuecThing Demo](https://github.com/UniRTOS/unirtos-quecthing-demo/blob/main/README.md), which already integrates the component and demonstrates simulated sensors, cloud control and onboard GNSS.

## Run the companion demo

Install the development environment following the [UniRTOS Quick Start](https://www.quectel.com.cn/unirtos/docs?docs_page=%E5%BF%AB%E9%80%9F%E4%B8%8A%E6%89%8B/%E5%BF%AB%E9%80%9F%E4%B8%8A%E6%89%8B.html). Open PowerShell in the directory where you want to store the project and run:

```powershell
unirtos-cli new -r unirtos-quecthing-demo -v 0.1.0
cd unirtos-quecthing-demo-0.1.0
unirtos-cli env-setup
```

The CLI downloads SDK 1.0.7 and component 0.1.0 according to the demo's `env_config.json`. The component's default location is `C:\Users\<username>\.unirtos\libraries\unirtos-quecthing\v0.1.0`.

Open `config/quecthing_config.h` in the demo and enter your Product Key and Product Secret. Import and publish `config/eg800z_sensor.json` for the same cloud product. Then run from the demo directory:

```powershell
unirtos-cli build
```

The firmware is generated at `qos_build/release/quecthing_quecaudio_gnss_demo/at_command.hbinpkg`. Follow the [demo instructions](https://github.com/UniRTOS/unirtos-quecthing-demo/blob/main/README.md) for hardware connections, product creation, flashing and verification. When running or modifying the demo, its component dependency and CMake linkage are already configured.

## Integrate into your application

### 1. Declare dependencies and initialize the environment

Open `env_config.json` in your application's root directory. Confirm that the target module is `EG800ZCN_LG`, select SDK 1.0.7 and add the component below to `libraries.list`. Keep the application's existing `build` configuration and other dependencies.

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

Save the file and run `unirtos-cli env-setup` from the application directory. The CLI prepares the SDK and component; manual library or header copying is unnecessary.

### 2. Link the component in the application's CMake file

Open `CMakeLists.txt` in the application root and add `target_link_libraries(...)` after the existing `add_library(...)` that creates the application target. For example, for target `my_app` and source `src/app_main.c`:

```cmake
add_library(my_app STATIC src/app_main.c)
target_link_libraries(my_app PRIVATE unirtos-quecthing)
```

If the first line already exists, add only the second line. Replace `my_app` with the target name used by your existing `add_library`; if it uses `${target}`, use `${target}` in the second line as well. `PRIVATE` makes the dependency apply to this application. Keep `unirtos-quecthing` as the component name.

### 3. Call the API from application code

Add the following include to each C source file that calls QuecThing APIs:

```c
#include "Ql_iotApi.h"
```

The main APIs below follow their typical order of use. See [include/Ql_iotApi.h](include/Ql_iotApi.h) for full parameter and return-value definitions.

| Operation | Main APIs | Location in the companion demo |
| --- | --- | --- |
| Initialize, register callbacks, configure credentials and endpoint, request a connection | `Ql_iotInit`, `Ql_iotConfigSetEventCB`, `Ql_iotConfigSetProductinfo`, `Ql_iotConfigSetServer`, `Ql_iotConfigSetConnmode` | `qth_start_cloud()` in `src/quecthing_app.c` |
| Encode properties by model ID and report them | `Ql_iotTtlvIdAdd*`, `Ql_iotCmdBusPhymodelReport`, `Ql_iotTtlvFree` | `qth_add_properties()`, `qth_send_properties()` |
| Handle cloud writes and queries and acknowledge queries | `Ql_iotTtlvIdGet*`, `Ql_iotCmdBusPhymodelAck` | `qth_event_callback()`, `qth_send_properties()` |
| Report external GNSS NMEA data | `Ql_iotCmdBusLocReportOutside_ex` | `qth_send_location()` |

These application functions are in the demo's `src/quecthing_app.c`. Enter product credentials in the demo's `config/quecthing_config.h`. The component's `include/qhal_sdk_config.h` declares SDK feature switches; running the demo does not require entering credentials in that header.

Build from your application directory with `unirtos-cli build`. After changing SDK or component versions, run `unirtos-cli env-setup`, `unirtos-cli clean` and `unirtos-cli build` in that order.

## Project layout

```text
unirtos-quecthing/
├─ include/                         # API declarations, types and SDK feature switches
├─ prebuilt/EG800ZCN_LG/libqth_sdk.a # Prebuilt QuecThing SDK library
├─ tls/                             # TLS and network adaptation sources
├─ examples/                        # API references, excluded from the default build
├─ CMakeLists.txt                   # Export the component target and add TLS adaptation
├─ version.txt                     # Component version
└─ LICENSE.txt                     # License information
```

`examples/Ql_iotMain.c` demonstrates general API calls, and `examples/example_qthsdk.c` shows task startup. Use the companion demo for the complete EG800ZCN_LG board workflow. An application with its own entry point does not need to add these two reference files.

## License

The UniRTOS integration source code, examples and documentation are licensed under the Apache License 2.0; see [LICENSE.txt](LICENSE.txt). The SDK headers in `include/`, the SDK library in `prebuilt/` and third-party dependencies provided by the SDK retain their respective license terms.
