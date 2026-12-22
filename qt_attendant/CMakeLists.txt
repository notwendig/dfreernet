cmake_minimum_required(VERSION 3.21)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
  project(qt_attendant VERSION 2.0.2 LANGUAGES CXX)
  set(CMAKE_CXX_STANDARD 17)
  set(CMAKE_CXX_STANDARD_REQUIRED ON)
  set(CMAKE_CXX_EXTENSIONS OFF)
  include(CTest)
endif()
if(NOT CMAKE_SYSTEM_NAME STREQUAL "Linux")
  message(FATAL_ERROR "qt_attendant requires Linux SocketCAN")
endif()
find_package(Qt6 6.10 REQUIRED COMPONENTS Core Gui Widgets Bluetooth LinguistTools)
include("${CMAKE_CURRENT_SOURCE_DIR}/seat_scene_3d.cmake")
add_library(attendant_core STATIC
    BatteryStatus.cpp
    ConfiguredNames.cpp
    StartupReady.cpp
    StartupTables.cpp
    ModuleEnrollment.cpp
    StartupConfig.cpp
    internal/StartupConfig/Exchange.cpp
    RegisteredResume.cpp
    SeatingSelection.cpp
    SeatingNavigation.cpp
    CanControl.cpp
    CapturePlayback.cpp
    Input.cpp
    State.cpp
    AttendantState.cpp
)
target_include_directories(attendant_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(attendant_core PUBLIC Qt6::Core)
target_compile_options(attendant_core PRIVATE -Wall -Wextra -Wpedantic)
add_library(attendant_runtime STATIC
    CanObserver.cpp
    TransmitFrame.cpp
    CanTransmitter.cpp
    ConfigurationRead.cpp
    AttendantController.cpp
    ble_protocol.cpp
    ble/Command.cpp
    ble/Status.cpp
    ble/Session.cpp
    ble/Reassembly.cpp
    BleBridge.cpp
)
set_target_properties(attendant_runtime PROPERTIES AUTOMOC ON)
target_link_libraries(attendant_runtime PUBLIC
    attendant_core
    Qt6::Gui
)
target_compile_options(attendant_runtime PRIVATE -Wall -Wextra -Wpedantic)
add_library(attendant_ble STATIC BleServer.cpp)
set_target_properties(attendant_ble PROPERTIES AUTOMOC ON)
target_link_libraries(attendant_ble PUBLIC
    attendant_runtime
    Qt6::Bluetooth
)
target_compile_options(attendant_ble PRIVATE -Wall -Wextra -Wpedantic)
qt6_wrap_ui(ATTENDANT_UI_HEADERS attendant_window.ui preferences_dialog.ui playback_window.ui seat_panel.ui)
add_library(attendant_widgets STATIC
    HotkeyLabel.cpp
    hotkey_hint.cpp
    JoystickView.cpp
    SeatView.cpp
    SeatPanel.cpp
    HotkeyButton.cpp
    CjsmSoftkey.cpp
    BatteryGauge.cpp
    AttendantWindow.cpp
    PlaybackWindow.cpp
    ${ATTENDANT_UI_HEADERS}
)
set_target_properties(attendant_widgets PROPERTIES AUTOMOC ON)
target_link_libraries(attendant_widgets PUBLIC
    attendant_runtime
    attendant_seat3d
    Qt6::Widgets
)
target_include_directories(attendant_widgets PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_compile_options(attendant_widgets PRIVATE -Wall -Wextra -Wpedantic)
add_library(attendant_tray STATIC
    TrayController.cpp
    app_icon.cpp
)
set_target_properties(attendant_tray PROPERTIES AUTOMOC ON)
target_link_libraries(attendant_tray PUBLIC
    attendant_widgets
    Qt6::Widgets
)
target_compile_options(attendant_tray PRIVATE -Wall -Wextra -Wpedantic)
qt_add_executable(qt_attendant main.cpp ShutdownSignals.cpp)
target_compile_definitions(qt_attendant PRIVATE ATTENDANT_VERSION="${PROJECT_VERSION}")
set_target_properties(qt_attendant PROPERTIES AUTOMOC ON)
target_link_libraries(qt_attendant PRIVATE
    attendant_tray
    attendant_ble
)
target_compile_options(qt_attendant PRIVATE -Wall -Wextra -Wpedantic)
qt_add_translation(ATTENDANT_QM "${CMAKE_CURRENT_SOURCE_DIR}/../translations/rnet_de_DE.ts")
qt_add_resources(qt_attendant attendant_translations PREFIX /i18n BASE "${CMAKE_CURRENT_BINARY_DIR}" FILES ${ATTENDANT_QM})
set_target_properties(qt_attendant PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
set(ATTENDANT_SEATING_PDF "" CACHE FILEPATH "Optional local Permobil Assignable buttons Quick start PDF")
if(ATTENDANT_SEATING_PDF)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  set(ATTENDANT_ARTWORK_PYTHON "${Python3_EXECUTABLE}" CACHE FILEPATH "Python with Pillow, NumPy, SciPy and fontTools for seating vector import")
  set(ATTENDANT_SEATING_ARTWORK "${CMAKE_BINARY_DIR}/attendant-seating-artwork")
  add_custom_command(OUTPUT "${ATTENDANT_SEATING_ARTWORK}/manifest.json" "${ATTENDANT_SEATING_ARTWORK}/seating-vectors.json"
    COMMAND "${ATTENDANT_ARTWORK_PYTHON}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/import_seating_artwork.py"
      "${ATTENDANT_SEATING_PDF}" --output "${ATTENDANT_SEATING_ARTWORK}"
    DEPENDS "${ATTENDANT_SEATING_PDF}" "${CMAKE_CURRENT_SOURCE_DIR}/tools/import_seating_artwork.py"
      "${CMAKE_CURRENT_SOURCE_DIR}/tools/vectorize_seating_artwork.py"
    VERBATIM)
  add_custom_target(attendant_seating_artwork DEPENDS "${ATTENDANT_SEATING_ARTWORK}/manifest.json")
  add_dependencies(qt_attendant attendant_seating_artwork)
  install(DIRECTORY "${ATTENDANT_SEATING_ARTWORK}/" DESTINATION bin/attendant-seating-artwork)
endif()
install(TARGETS qt_attendant RUNTIME DESTINATION bin)
install(FILES dfreernet-attendant.desktop DESTINATION share/applications)
install(FILES icons/dfreernet-attendant.svg DESTINATION share/icons/hicolor/scalable/apps)
install(FILES README.md README.de.md DESTINATION share/doc/dfreernet/qt_attendant)
install(FILES attendant_window.ui preferences_dialog.ui playback_window.ui seat_panel.ui DESTINATION share/doc/dfreernet/qt_attendant)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-safe-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-cjsm2-drive-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-cjsm2-seating-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-settings-display-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-settings-hotkeys-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-settings-hotkeys-seating-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-settings-seat-labels-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-widgets-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-widgets-en.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-widgets-playback-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-seating-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-ics-lift-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-ics-backrest-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-ics-tilt-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-seat-pending-en.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-configured-names-demo.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-tray-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-power-on-wait-de.png"
        "${CMAKE_CURRENT_SOURCE_DIR}/../docs/screens/attendant-registered-resume-de.png"
        DESTINATION share/doc/dfreernet/docs/screens OPTIONAL)
if(BUILD_TESTING)
  find_package(Qt6 REQUIRED COMPONENTS Test)
  add_executable(attendant_seat3d_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_seat3d_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_seat3d_test/Seat3DTest.cpp"
  )
  set_target_properties(attendant_seat3d_test PROPERTIES AUTOMOC ON)
  target_link_libraries(attendant_seat3d_test PRIVATE
      attendant_seat3d
      Qt6::Test
  )
  add_test(NAME attendant_seat3d_model COMMAND attendant_seat3d_test)
  set_tests_properties(attendant_seat3d_model PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
  add_executable(attendant_seat3d_preview EXCLUDE_FROM_ALL tools/seat3d_preview.cpp)
  target_link_libraries(attendant_seat3d_preview PRIVATE attendant_seat3d)
  add_executable(attendant_seat3d_layers EXCLUDE_FROM_ALL tools/seat3d_layers.cpp)
  target_link_libraries(attendant_seat3d_layers PRIVATE attendant_seat3d)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_executable(attendant_ble_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_ble_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_ble_test/BleTest.cpp"
  )
  set_target_properties(attendant_ble_test PROPERTIES AUTOMOC ON)
  target_link_libraries(attendant_ble_test PRIVATE
      attendant_runtime
      Qt6::Test
  )
  add_test(NAME attendant_ble_protocol COMMAND attendant_ble_test)
  set_tests_properties(attendant_ble_protocol PROPERTIES TIMEOUT 20)
  add_executable(attendant_configuration_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_configuration_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_configuration_test/ConfigurationTest.cpp"
  )
  set_target_properties(attendant_configuration_test PROPERTIES AUTOMOC ON)
  target_link_libraries(attendant_configuration_test PRIVATE
      attendant_runtime
      Qt6::Test
  )
  add_test(NAME attendant_configuration_names COMMAND attendant_configuration_test)
  set_tests_properties(attendant_configuration_names PROPERTIES TIMEOUT 25)
  add_executable(attendant_seating_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_seating_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_seating_test/SeatingTest.cpp"
  )
  set_target_properties(attendant_seating_test PROPERTIES AUTOMOC ON)
  target_link_libraries(attendant_seating_test PRIVATE
      attendant_core
      Qt6::Test
  )
  add_test(NAME attendant_seating_selection COMMAND attendant_seating_test)
  set_tests_properties(attendant_seating_selection PROPERTIES TIMEOUT 20)
  add_executable(attendant_resume_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_resume_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_resume_test/ResumeTest.cpp"
  )
  set_target_properties(attendant_resume_test PROPERTIES AUTOMOC ON)
  target_link_libraries(attendant_resume_test PRIVATE
      attendant_core
      Qt6::Test
  )
  add_test(NAME attendant_registered_resume COMMAND attendant_resume_test)
  set_tests_properties(attendant_registered_resume PROPERTIES TIMEOUT 20)
  add_executable(attendant_tray_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_tray_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_tray_test/ReturnPendingWindow.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_tray_test/TrayTest.cpp"
  )
  set_target_properties(attendant_tray_test PROPERTIES AUTOMOC ON)
  target_link_libraries(attendant_tray_test PRIVATE
      attendant_tray
      Qt6::Test
  )
  target_compile_definitions(attendant_tray_test PRIVATE TRAY_TEST_TRANSLATIONS="${CMAKE_CURRENT_BINARY_DIR}/rnet_de_DE.qm")
  add_dependencies(attendant_tray_test qt_attendant)
  add_test(NAME attendant_system_tray COMMAND attendant_tray_test)
  set_tests_properties(attendant_system_tray PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
  add_test(NAME attendant_can_setup COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_can_setup_test.py")
  set_tests_properties(attendant_can_setup PROPERTIES TIMEOUT 20)
  add_test(NAME attendant_startup COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_startup_test.py" "$<TARGET_FILE:qt_attendant>")
  set_tests_properties(attendant_startup PROPERTIES TIMEOUT 25)
  add_test(NAME attendant_capture_decoder COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_capture_test.py")
  set_tests_properties(attendant_capture_decoder PROPERTIES TIMEOUT 20)
  add_executable(attendant_state_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_state_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_state_test/AttendantTest.cpp"
  )
  set_target_properties(attendant_state_test PROPERTIES AUTOMOC ON)
  target_link_libraries(attendant_state_test PRIVATE
      attendant_runtime
      Qt6::Test
  )
  add_test(NAME attendant_state COMMAND attendant_state_test)
  set_tests_properties(attendant_state PROPERTIES TIMEOUT 20)
  add_executable(attendant_widgets_test
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/attendant_widgets_test.cpp"
      "${CMAKE_CURRENT_SOURCE_DIR}/../tests/internal/attendant_widgets_test/WidgetsTest.cpp"
  )
  set_target_properties(attendant_widgets_test PROPERTIES AUTOMOC ON)
  target_link_libraries(attendant_widgets_test PRIVATE
      attendant_widgets
      Qt6::Test
  )
  target_compile_definitions(attendant_widgets_test PRIVATE WIDGET_TEST_TRANSLATIONS="${CMAKE_CURRENT_BINARY_DIR}/rnet_de_DE.qm")
  add_dependencies(attendant_widgets_test qt_attendant)
  add_test(NAME attendant_widgets_ui COMMAND attendant_widgets_test)
  set_tests_properties(attendant_widgets_ui PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 40)
endif()

if(NOT TARGET rnet_repository_policy)
  add_library(rnet_repository_policy STATIC ../src/repository_read_policy.cpp)
  target_compile_features(rnet_repository_policy PUBLIC cxx_std_17)
  target_include_directories(rnet_repository_policy PUBLIC ../src)
endif()
target_link_libraries(attendant_runtime PRIVATE rnet_repository_policy)
