cmake_minimum_required(VERSION 3.21)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(bgm_remote VERSION 2.0.2 LANGUAGES CXX)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  include(CTest)
endif()
find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets Bluetooth LinguistTools)
qt_policy(SET QTP0002 NEW)
set(ATTENDANT_SHARED "${CMAKE_CURRENT_SOURCE_DIR}/../qt_attendant")
include("${ATTENDANT_SHARED}/seat_scene_3d.cmake")
add_library(bgm_remote_runtime STATIC
    "${ATTENDANT_SHARED}/ble/Command.cpp"
    "${ATTENDANT_SHARED}/ble/Status.cpp"
    "${ATTENDANT_SHARED}/ble/Session.cpp"
    "${ATTENDANT_SHARED}/ble/Reassembly.cpp"
    RemoteClient.cpp
    "${ATTENDANT_SHARED}/ble_protocol.cpp"
)
set_target_properties(bgm_remote_runtime PROPERTIES AUTOMOC ON)
target_include_directories(bgm_remote_runtime PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${ATTENDANT_SHARED}")
target_link_libraries(bgm_remote_runtime PUBLIC
    Qt6::Core
    Qt6::Bluetooth
)
target_compile_options(bgm_remote_runtime PRIVATE -Wall -Wextra -Wpedantic)
qt6_wrap_ui(REMOTE_UI remote_window.ui "${ATTENDANT_SHARED}/seat_panel.ui")
add_library(bgm_remote_widgets STATIC
    "${ATTENDANT_SHARED}/hotkey_hint.cpp"
    "${ATTENDANT_SHARED}/HotkeyLabel.cpp"
    RemoteWindow.cpp
    "${ATTENDANT_SHARED}/JoystickView.cpp"
    "${ATTENDANT_SHARED}/SeatPanel.cpp"
    "${ATTENDANT_SHARED}/HotkeyButton.cpp"
    "${ATTENDANT_SHARED}/SeatView.cpp"
    "${ATTENDANT_SHARED}/SeatingSelection.cpp"
    "${ATTENDANT_SHARED}/SeatingNavigation.cpp"
    ${REMOTE_UI}
)
set_target_properties(bgm_remote_widgets PROPERTIES AUTOMOC ON)
target_include_directories(bgm_remote_widgets PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(bgm_remote_widgets PUBLIC
    bgm_remote_runtime
    attendant_seat3d
    Qt6::Widgets
)
target_compile_options(bgm_remote_widgets PRIVATE -Wall -Wextra -Wpedantic)
qt_add_executable(bgm_remote main.cpp "${ATTENDANT_SHARED}/app_icon.cpp")
target_link_libraries(bgm_remote PRIVATE bgm_remote_widgets)
qt_add_translation(REMOTE_QM "${CMAKE_CURRENT_SOURCE_DIR}/../translations/rnet_de_DE.ts")
qt_add_resources(bgm_remote remote_translations PREFIX /i18n BASE "${CMAKE_CURRENT_BINARY_DIR}" FILES ${REMOTE_QM})
if(ANDROID)
  message(FATAL_ERROR "Android uses the standalone Gradle project ../android_bgm_remote")
endif()
set_target_properties(bgm_remote PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
install(TARGETS bgm_remote RUNTIME DESTINATION bin)
if(BUILD_TESTING)
  find_package(Qt6 REQUIRED COMPONENTS Test)
  add_executable(bgm_remote_ui_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/bgm_remote_ui_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/bgm_remote_ui_test/RemoteUiTest.cpp"
  )
  set_target_properties(bgm_remote_ui_test PROPERTIES AUTOMOC ON)
  target_link_libraries(bgm_remote_ui_test PRIVATE
      bgm_remote_widgets
      Qt6::Test
  )
  add_test(NAME bgm_remote_ui COMMAND bgm_remote_ui_test)
  set_tests_properties(bgm_remote_ui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
endif()
