set(mbed "${SOURCE_TOP_DIR}/qos_components/components/mbedtls")
set(tls2 "${mbed}/mbedtls2")
set(port "${CMAKE_CURRENT_SOURCE_DIR}")
set(bin "${CMAKE_CURRENT_BINARY_DIR}")

set(qth_version "1.2")
if(DEFINED ENV{QTH_TLS_TCP_VERSION})
    set(qth_version "$ENV{QTH_TLS_TCP_VERSION}")
endif()
set(QTH_TLS_ENTROPY_SOURCE "${port}/uicc_entropy.c" CACHE FILEPATH
    "APP source defining int qth_tls_read_entropy(unsigned char *, size_t)")

add_library(qth_net OBJECT "${tls2}/library/net_sockets.c")
target_compile_definitions(qth_net PRIVATE lwip_close=qth_sdk_lwip_close)
target_include_directories(qth_net BEFORE PRIVATE "${tls2}/include" "${tls2}/library"
    "${tls2}/configs" "${SOURCE_SYS_OS_DIR}" "${SOURCE_SYS_DEBUG_DIR}")

if(qth_version STREQUAL "1.2")
    message(STATUS "QuecThing TCP TLS 1.2: EG800ZCN_LG platform API")
    add_library(qth_digest OBJECT "${tls2}/library/md.c" "${tls2}/library/sha256.c"
        "${tls2}/library/platform_util.c")
    target_compile_options(qth_digest PRIVATE -include "${port}/native_digest.h")
    target_include_directories(qth_digest BEFORE PRIVATE "${port}" "${tls2}/include"
        "${tls2}/library" "${SOURCE_SYS_OS_DIR}" "${SOURCE_SYS_DEBUG_DIR}")
    set(tls4 "${mbed}/mbedtls4")
    set(crypto "${tls4}/tf-psa-crypto")
    add_library(qth_name OBJECT hostname.c)
    target_compile_options(qth_name PRIVATE -UMBEDTLS_CONFIG_FILE)
    target_include_directories(qth_name BEFORE PRIVATE "${tls4}/include" "${tls4}/library"
        "${tls4}/configs" "${crypto}/include" "${crypto}/configs" "${crypto}/configs/ext" "${crypto}/core" "${crypto}/drivers/builtin/include"
        "${crypto}/drivers/builtin/src" "${SOURCE_SYS_OS_DIR}" "${SOURCE_SYS_DEBUG_DIR}")
    set(name_object "${bin}/hostname_verify.o")
    add_custom_command(OUTPUT "${name_object}"
        COMMAND "${CMAKE_LINKER}" -r --gc-sections -u qth_sdk_check_hostname
                "$<TARGET_OBJECTS:qth_name>" -o "${name_object}"
        DEPENDS qth_name "$<TARGET_OBJECTS:qth_name>" VERBATIM)
    set_source_files_properties("${name_object}" PROPERTIES EXTERNAL_OBJECT TRUE GENERATED TRUE)
    add_library(qth_tls_port STATIC "${name_object}" native.c socket_close.c "${QTH_TLS_ENTROPY_SOURCE}"
        $<TARGET_OBJECTS:qth_digest>)
    set(ec_mbed "${SOURCE_TOP_DIR}/qos_kernel/eigen_718/arch_prj/ql_common/middleware/thirdparty/mbedtls")
    # The EC718 public private_access.h also includes a library-only common.h.
    # Use the header present in both SDKs without importing the 2.x build configuration.
    set_source_files_properties(native.c PROPERTIES COMPILE_DEFINITIONS MBEDTLS_LIBRARY_COMMON_H)
    target_include_directories(qth_tls_port BEFORE PRIVATE "${ec_mbed}/include" "${ec_mbed}/configs"
        "${tls2}/include/mbedtls" "${SOURCE_SYS_OS_DIR}" "${SOURCE_SYS_DEBUG_DIR}"
        "${SOURCE_TOP_DIR}/qos_components/system/modem/include")
elseif(qth_version STREQUAL "1.3")
    message(STATUS "QuecThing TCP TLS 1.3: SDK APP TLS with UICC entropy")
    include("${port}/tls13/backend.cmake")
else()
    message(FATAL_ERROR "QTH_TLS_TCP_VERSION must be 1.2 or 1.3")
endif()

add_library(qth_callbacks OBJECT callbacks.c)
if(qth_version STREQUAL "1.3")
    target_compile_definitions(qth_callbacks PRIVATE QTH_APP_TLS13=1)
endif()
set(app_tls "${bin}/qth_app_tls.o")
set(wrap_flags "${bin}/qth_wrap.rsp")
add_custom_command(OUTPUT "${app_tls}" "${wrap_flags}"
    COMMAND "${Python_EXECUTABLE}" "${port}/link.py" "${CMAKE_C_COMPILER}" "${qth_version}"
        "${qth_archive}" "$<TARGET_FILE:qth_tls_port>" "$<TARGET_OBJECTS:qth_net>"
        "$<TARGET_OBJECTS:qth_callbacks>" "${app_tls}" "${wrap_flags}"
    DEPENDS "${qth_archive}" qth_tls_port qth_net qth_callbacks "$<TARGET_OBJECTS:qth_net>"
        "$<TARGET_OBJECTS:qth_callbacks>" "${port}/link.py" "${port}/dispatch.S"
    VERBATIM)
add_custom_target(qth_app_tls_build DEPENDS "${app_tls}" "${wrap_flags}")
add_dependencies(ap_application qth_app_tls_build)
add_firmware_link_libraries("${app_tls}")
target_link_options(ap_application PRIVATE "LINKER:@${wrap_flags}")
set_property(TARGET ap_application APPEND PROPERTY LINK_DEPENDS "${wrap_flags}" "${ldscript}")

# The SDK recreates the APP's linker script during configure. Mark only the
# P4 machine code in its existing flash section; the SDK and gccout scripts
# remain source inputs. Other APP components retain the platform TLS ABI.
function(qth_mark_app_text)
    file(REAL_PATH "${ldscript}" app_script)
    cmake_path(IS_PREFIX BINARY_TOP_DIR "${app_script}" NORMALIZE in_app_build)
    if(NOT in_app_build)
        message(FATAL_ERROR "Expected an APP build copy of the EC718 linker script: ${app_script}")
    endif()
    file(READ "${app_script}" layout)
    if(layout MATCHES "__qth_p4_begin")
        return()
    endif()
    string(REGEX MATCHALL "\\*\\(\\.text\\*\\)" anchors "${layout}")
    list(LENGTH anchors anchor_count)
    if(NOT anchor_count EQUAL 1)
        message(FATAL_ERROR "Unexpected EC718 APP flash text layout")
    endif()
    set(p4_text ". = ALIGN(4);\n    __qth_p4_begin = .;\n    *libqth_sdk.a:(.text .text.*)\n    __qth_p4_end = .;\n    *(.text*)")
    string(REPLACE "*(.text*)" "${p4_text}" layout "${layout}")
    file(WRITE "${app_script}" "${layout}")
endfunction()

cmake_language(DEFER DIRECTORY "${CMAKE_SOURCE_DIR}" CALL qth_mark_app_text)
