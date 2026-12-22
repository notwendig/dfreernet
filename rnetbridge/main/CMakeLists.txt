set(bridge_sources "main.cpp" "can_transport.cpp" "dtls_can_transport.cpp" "../core/registration.cpp" "../core/control.cpp" "../core/seating.cpp" "../core/bgm.cpp" "ui_metadata.cpp")
if(CONFIG_RNETBRIDGE_BLE_ENABLED)
    list(APPEND bridge_sources "ble_service.c")
endif()
idf_component_register(SRCS ${bridge_sources}
    INCLUDE_DIRS "." "../core"
    REQUIRES esp_driver_twai esp_wifi esp_event esp_netif esp_http_server nvs_flash esp_timer lwip bt mbedtls esp-tls espressif__cjson)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)

if(CONFIG_RNETBRIDGE_REGISTRATION_ENABLED)
    set(RNETBRIDGE_ENROLLMENT_PROFILE "${CMAKE_CURRENT_SOURCE_DIR}/../private/enrollment.json" CACHE FILEPATH "Private enrollment profile")
    set(profile_header "${CMAKE_CURRENT_SOURCE_DIR}/enrollment_profile.generated.hpp")
    set(ui_config_dependency)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../private/ui-config.json")
        list(APPEND ui_config_dependency "${CMAKE_CURRENT_SOURCE_DIR}/../private/ui-config.json")
    endif()
    add_custom_command(OUTPUT "${profile_header}"
        COMMAND "${PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/../tools/build_enrollment_profile.py"
            "${RNETBRIDGE_ENROLLMENT_PROFILE}" "${profile_header}"
        DEPENDS ${ui_config_dependency} "${RNETBRIDGE_ENROLLMENT_PROFILE}" "${CMAKE_CURRENT_SOURCE_DIR}/../tools/build_enrollment_profile.py"
        VERBATIM)
    add_custom_target(rnetbridge_enrollment_profile DEPENDS "${profile_header}")
    add_dependencies(${COMPONENT_LIB} rnetbridge_enrollment_profile)
endif()
