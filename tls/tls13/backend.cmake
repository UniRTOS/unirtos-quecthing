set(tls13_port "${CMAKE_CURRENT_LIST_DIR}")
set(tls4 "${mbed}/mbedtls4")
set(crypto "${tls4}/tf-psa-crypto")
file(GLOB core_sources CONFIGURE_DEPENDS "${tls4}/library/*.c"
    "${crypto}/core/*.c" "${crypto}/drivers/builtin/src/*.c")
list(REMOVE_ITEM core_sources "${tls4}/library/net_sockets.c")
# The SDK version uses C rand() here. Keep its zeroization and time utilities
# and provide the component's checked entropy entry point separately.
set_source_files_properties("${crypto}/drivers/builtin/src/platform_util.c" PROPERTIES
    COMPILE_DEFINITIONS "mbedtls_platform_get_entropy=qth_unused_sdk_entropy")
add_library(qth_tls_port STATIC ${core_sources}
    "${tls13_port}/abi.c" "${tls13_port}/platform.c" "${tls13_port}/locks.c" "${port}/socket_close.c" "${QTH_TLS_ENTROPY_SOURCE}")
target_include_directories(qth_tls_port BEFORE PRIVATE
    "${tls13_port}" "${tls4}/include" "${tls4}/library" "${tls4}/configs"
    "${crypto}/include" "${crypto}/configs" "${crypto}/configs/ext" "${crypto}/core"
    "${crypto}/drivers/builtin/include" "${crypto}/drivers/builtin/src"
    "${SOURCE_SYS_OS_DIR}" "${SOURCE_SYS_DEBUG_DIR}" "${SOURCE_TOP_DIR}/qos_components/system/hal"
    "${SOURCE_TOP_DIR}/qos_components/system/modem/include")
target_compile_options(qth_tls_port PRIVATE -UMBEDTLS_CONFIG_FILE)
target_compile_definitions(qth_tls_port PRIVATE
    TF_PSA_CRYPTO_USER_CONFIG_FILE="qth_crypto_config.h"
    MBEDTLS_USER_CONFIG_FILE="qth_tls_config.h")

