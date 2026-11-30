set(qth_archive "${CMAKE_CURRENT_LIST_DIR}/prebuilt/${build_project}/libqth_sdk.a")
if(NOT EXISTS "${qth_archive}")
    message(FATAL_ERROR "No QuecThing archive for ${build_project}")
endif()

file(SHA256 "${ARCH_GCCOUT_DIR}/libraries/qos_app_api_map.o" qth_api_hash)
file(SHA256 "${ARCH_GCCOUT_DIR}/images/firmware_base_release_pack.7z" qth_base_hash)
if(NOT qth_api_hash STREQUAL "aa9877488902cd03abf0f9d1b7d82fede3fc7f5923b9ba0bc972d86cdb52e8ed" OR
   NOT qth_base_hash STREQUAL "9514d79c31d7022ff434eb79ab939eef00fc80f11ea5adef8cedab5b3b108055")
    message(FATAL_ERROR "QuecThing requires the EG800ZCN_LG platform from SDK 8480732")
endif()

# The SDK adds this exact archive to the final APP link.
add_library(unirtos-quecthing STATIC IMPORTED GLOBAL)
set_target_properties(unirtos-quecthing PROPERTIES
    IMPORTED_LOCATION "${qth_archive}"
    INTERFACE_INCLUDE_DIRECTORIES "${CMAKE_CURRENT_LIST_DIR}/include")
add_subdirectory(tls)
