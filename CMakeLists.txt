cmake_minimum_required(VERSION 3.21)
project(dfreernet VERSION 2.0.2 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)
add_library(rnet_repository_policy STATIC src/repository_read_policy.cpp)
target_compile_features(rnet_repository_policy PUBLIC cxx_std_17)
target_include_directories(rnet_repository_policy PUBLIC src)

add_library(rnet_core STATIC
    src/document/ArchiveReader.cpp
    src/repository_target.cpp
    src/pe/Resource.cpp
    src/pe/MenuItem.cpp
    src/pe/TextResource.cpp
    src/pe/Import.cpp
    src/pe/Section.cpp
    src/pe/PeImage.cpp
    src/catalog/RndDecoder.cpp
    src/catalog/ParameterDefinition.cpp
    src/catalog/StorageItem.cpp
    src/catalog/StorageSection.cpp
    src/catalog/StorageGroup.cpp
    src/catalog/StorageMap.cpp
    src/catalog/PredefinedEditor.cpp
    src/catalog/ParameterCatalog.cpp
    src/document.cpp
    src/internal/document/Writer.cpp
    src/document/RepositoryFile.cpp
    src/document/RepositorySection.cpp
    src/document/RepositoryLayout.cpp
    src/document/RnetDocument.cpp
    src/values.cpp
    src/document/DocumentValue.cpp
    src/document/ParameterChoice.cpp
    src/can/CapturedBlockAssembler.cpp
    src/can/CanFrame.cpp
    src/can/CanTransport.cpp
    src/can/CanResponseTimeout.cpp
    src/can/PopRejected.cpp
    src/can/RepositoryAcquireRejected.cpp
    src/can/CanRepositoryReader.cpp
    src/can/ControllerReadbackError.cpp
    src/can/Pid68ProgramResult.cpp
    src/can/CanRepositoryWriter.cpp
    src/can/CanPid68Writer.cpp
    src/document/RepositoryTarget.cpp
)
target_compile_features(rnet_core PUBLIC cxx_std_17)
target_link_libraries(rnet_core PUBLIC rnet_repository_policy)
target_include_directories(rnet_core PUBLIC src)
target_compile_options(rnet_core PRIVATE -Wall -Wextra -Wpedantic)
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  find_package(Threads REQUIRED)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  find_package(ZLIB REQUIRED)
  find_package(Qt6 6.10 REQUIRED COMPONENTS Core Sql)
  set(RNET_RESOURCE_CPP "${CMAKE_CURRENT_BINARY_DIR}/generated/runtime_resource_data.cpp")
  add_custom_command(OUTPUT "${RNET_RESOURCE_CPP}"
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/embed_resources.py" "${CMAKE_CURRENT_SOURCE_DIR}/resources" "${RNET_RESOURCE_CPP}"
    DEPENDS scripts/embed_resources.py resources/SHA256SUMS resources/dfreernet.sqlite3 VERBATIM)
  target_sources(rnet_core PRIVATE
      src/configuration_labels.cpp
      src/runtime_resources.cpp
      src/internal/runtime_resources/Database.cpp
      "${RNET_RESOURCE_CPP}"
  )
  target_link_libraries(rnet_core PUBLIC
      ZLIB::ZLIB
      Qt6::Core
      Qt6::Sql
  )
  find_package(Qt6 6.10 REQUIRED COMPONENTS Widgets DBus LinguistTools)
  add_subdirectory(qt_iredit qt_iredit_build)
  option(DFREERNET_BUILD_ATTENDANT "Build the Qt Widgets attendant emulator" ON)
  if(DFREERNET_BUILD_ATTENDANT)
    add_subdirectory(qt_attendant qt_attendant_build)
    add_subdirectory(qt_bgm_remote qt_bgm_remote_build)
  endif()
  qt_add_translation(RNET_QM_FILES translations/rnet_de_DE.ts)
  qt6_wrap_ui(RNET_UI_HEADERS src/qt/clock_settings.ui src/qt/distance_dialog.ui src/qt/system_timers_dialog.ui)
  add_library(rnet_controller_result STATIC src/qt/controller_write_result.cpp)
  target_link_libraries(rnet_controller_result PUBLIC Qt6::Core)
  add_library(rnet_qt_ui STATIC
      src/qt/window.cpp
      src/qt/internal/window/ChangedValueDelegate.cpp
      src/qt/Row.cpp
      src/qt/TableModel.cpp
      src/qt/Filter.cpp
      src/qt/Window.cpp
      ${RNET_UI_HEADERS}
      src/qt/CanSendQueue.cpp
      src/qt/can_frame_table.cpp
      src/qt/internal/can_frame_table/SortItem.cpp
      src/qt/CanFrameTable.cpp
      src/qt/CanViewControls.cpp
      src/qt/UiError.cpp
      src/qt/Languages.cpp
      src/qt/ParameterValueEditor.cpp
      src/qt/internal/ParameterValueEditor/RawIntegerValidator.cpp
      src/qt/icons.cpp
      src/qt/StartupDialog.cpp
      src/qt/AppSettings.cpp
      src/qt/SettingsDialog.cpp
      src/qt/CanHeartbeatIndicator.cpp
      src/qt/RnetClockValue.cpp
      src/qt/RnetDistanceValue.cpp
      src/qt/SleepInhibitor.cpp
      src/qt/HazardBlinkCycle.cpp
  )
  target_compile_definitions(rnet_qt_ui PUBLIC DFREERNET_VERSION="${PROJECT_VERSION}")
  qt_add_resources(rnet_qt_ui rnet_translations PREFIX "/i18n" BASE "${CMAKE_CURRENT_BINARY_DIR}" FILES ${RNET_QM_FILES})
  qt_add_resources(rnet_qt_ui rnet_illustrations PREFIX "/art" BASE "${CMAKE_CURRENT_SOURCE_DIR}/resources/illustrations" FILES "${CMAKE_CURRENT_SOURCE_DIR}/resources/illustrations/sick-wheelchair.png")
  target_link_libraries(rnet_qt_ui PRIVATE
      rnet_controller_result
      PUBLIC
      rnet_core
      Qt6::Widgets
      Qt6::DBus
      Threads::Threads
  )
  target_include_directories(rnet_qt_ui PUBLIC src/qt PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
  target_compile_options(rnet_qt_ui PRIVATE -Wall -Wextra -Wpedantic)
  add_executable(dfreernet src/qt/main.cpp)
  target_link_libraries(dfreernet PRIVATE rnet_qt_ui)
  add_executable(rnet_can_rx_bridge src/can_rx_bridge.cpp)
  target_compile_options(rnet_can_rx_bridge PRIVATE -Wall -Wextra -Wpedantic)
  add_executable(rnet_serial_query tests/serial_query.cpp tests/internal/serial_query/Query.cpp)
  target_compile_options(rnet_serial_query PRIVATE -Wall -Wextra -Wpedantic)
  add_executable(rnet_config_read
      tests/config_read.cpp
      src/can_socket.cpp
      src/internal/can_socket/InterfaceLease.cpp
      src/internal/can_socket/SocketCanReadTransport.cpp
      src/can_stdio.cpp
      src/internal/can_stdio/StdioReadTransport.cpp
  )
  if(TARGET qt_attendant)
    add_dependencies(qt_attendant rnet_config_read)
  endif()
  target_link_libraries(rnet_config_read PRIVATE rnet_core)
  target_compile_options(rnet_config_read PRIVATE -Wall -Wextra -Wpedantic)
  add_dependencies(dfreernet rnet_config_read rnet_serial_query)
  add_executable(rnet_program_pid68
      src/program_pid68.cpp
      src/can_socket.cpp
      src/internal/can_socket/InterfaceLease.cpp
      src/internal/can_socket/SocketCanReadTransport.cpp
  )
  target_link_libraries(rnet_program_pid68 PRIVATE rnet_core)
  target_compile_options(rnet_program_pid68 PRIVATE -Wall -Wextra -Wpedantic)
  add_executable(rnet_program_controller
      src/program_controller.cpp
      src/can_socket.cpp
      src/internal/can_socket/InterfaceLease.cpp
      src/internal/can_socket/SocketCanReadTransport.cpp
  )
  target_link_libraries(rnet_program_controller PRIVATE rnet_core)
  add_dependencies(dfreernet rnet_program_controller)
  install(TARGETS dfreernet rnet_config_read rnet_program_controller rnet_serial_query RUNTIME DESTINATION bin)
  install(FILES resources/dfreernet.sqlite3 resources/SHA256SUMS DESTINATION share/dfreernet)
  if(BUILD_TESTING)
    add_executable(rnet_pid68_socket_policy_test
        tests/pid68_socket_policy_test.cpp
        src/can_socket.cpp
        src/internal/can_socket/InterfaceLease.cpp
        src/internal/can_socket/SocketCanReadTransport.cpp
    )
    target_link_libraries(rnet_pid68_socket_policy_test PRIVATE rnet_core)
  endif()
endif()
if(BUILD_TESTING)
  add_executable(rnet_write_plan_test tests/write_plan_test.cpp)
  target_link_libraries(rnet_write_plan_test PRIVATE rnet_core)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/pid68-before-full.R-net")
  add_test(NAME controller_write_plan COMMAND rnet_write_plan_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/pid68-before-full.R-net" "--bundled" "${CMAKE_CURRENT_BINARY_DIR}/write-plan-fixtures")
  endif()
  add_executable(rnet_can_writer_test
      tests/internal/can_writer_test/functions.cpp
      tests/can_writer_test.cpp
      tests/internal/can_writer_test/Peer.cpp
  )
  target_link_libraries(rnet_can_writer_test PRIVATE rnet_core)
  if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/pid68-before-v22.bin")
  add_test(NAME bounded_pid68_programming COMMAND rnet_can_writer_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/pid68-before-v22.bin")
  endif()
  if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    find_package(Qt6 REQUIRED COMPONENTS Test)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    add_executable(rnet_repository_target_test
        tests/internal/can_writer_test/functions.cpp
        tests/internal/can_writer_test/Peer.cpp
        tests/repository_target_test.cpp
        tests/internal/repository_target_test/Bus.cpp
        tests/internal/repository_target_test/ReadbackRacePeer.cpp
        tests/internal/repository_target_test/RepositoryTargetTest.cpp
    )
    set_target_properties(rnet_repository_target_test PROPERTIES AUTOMOC ON)
    target_link_libraries(rnet_repository_target_test PRIVATE
        rnet_core
        Qt6::Test
        rnet_controller_result
    )
    add_test(NAME controller_repository_target COMMAND rnet_repository_target_test)
    set_tests_properties(controller_repository_target PROPERTIES TIMEOUT 25)
    add_executable(rnet_configuration_labels_test
        tests/configuration_labels_test.cpp
        tests/internal/configuration_labels_test/LabelsTest.cpp
    )
    set_target_properties(rnet_configuration_labels_test PROPERTIES AUTOMOC ON)
    target_link_libraries(rnet_configuration_labels_test PRIVATE
        rnet_core
        Qt6::Test
    )
    add_test(NAME configuration_display_names COMMAND rnet_configuration_labels_test)
    add_test(NAME configuration_stdio_transport COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/configuration_stdio_test.py" "$<TARGET_FILE:rnet_config_read>")
    set_tests_properties(configuration_stdio_transport PROPERTIES TIMEOUT 20)
    add_library(configuration_read_test_entry OBJECT tests/config_read.cpp)
    target_compile_definitions(configuration_read_test_entry PRIVATE main=configuration_helper_main)
    target_link_libraries(configuration_read_test_entry PRIVATE rnet_core)
    add_executable(rnet_config_probe_test
        $<TARGET_OBJECTS:configuration_read_test_entry>
        tests/config_probe_test.cpp
        tests/internal/config_probe_test/FakeTransport.cpp
        tests/internal/config_probe_test/Result.cpp
    )
    target_link_libraries(rnet_config_probe_test PRIVATE rnet_core)
    target_compile_options(rnet_config_probe_test PRIVATE -Wall -Wextra -Wpedantic)
    add_test(NAME configuration_sparse_nodes COMMAND rnet_config_probe_test)
    add_test(NAME configuration_capture_audit COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/configuration_audit_test.py")
    add_test(NAME sqlite_catalog_integrity COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/sqlite_catalog_test.py")
    add_test(NAME qt_translation_catalog COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/tests/translations_test.py")
    add_executable(rnet_standalone_test
        tests/standalone_test.cpp
        tests/internal/standalone_test/StandaloneTest.cpp
    )
    set_target_properties(rnet_standalone_test PROPERTIES AUTOMOC ON)
    target_link_libraries(rnet_standalone_test PRIVATE
        rnet_qt_ui
        Qt6::Test
    )
    add_test(NAME qt_standalone_resources COMMAND rnet_standalone_test)
    set_tests_properties(qt_standalone_resources PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
    find_program(DBUS_RUN_SESSION dbus-run-session REQUIRED)
    add_executable(rnet_blink_test
        tests/hazard_blink_cycle_test.cpp
        tests/internal/hazard_blink_cycle_test/HazardBlinkCycleTest.cpp
    )
    set_target_properties(rnet_blink_test PROPERTIES AUTOMOC ON)
    target_link_libraries(rnet_blink_test PRIVATE
        rnet_qt_ui
        Qt6::Test
    )
    add_test(NAME qt_hazard_blink_cycle COMMAND rnet_blink_test)
    set_tests_properties(qt_hazard_blink_cycle PROPERTIES TIMEOUT 20)
    add_executable(rnet_sleep_test
        tests/internal/sleep_inhibitor_test/FakeLogind.cpp
        tests/sleep_inhibitor_test.cpp
        tests/internal/sleep_inhibitor_test/FakeIdle.cpp
        tests/internal/sleep_inhibitor_test/SleepTest.cpp
    )
    set_target_properties(rnet_sleep_test PROPERTIES AUTOMOC ON)
    target_link_libraries(rnet_sleep_test PRIVATE
        rnet_qt_ui
        Qt6::Test
    )
    add_test(NAME qt_sleep_inhibitor COMMAND "${DBUS_RUN_SESSION}" -- $<TARGET_FILE:rnet_sleep_test>)
    set_tests_properties(qt_sleep_inhibitor PROPERTIES TIMEOUT 20)
    add_executable(rnet_preferences_test
        tests/preferences_test.cpp
        tests/internal/preferences_test/PreferencesTest.cpp
    )
    set_target_properties(rnet_preferences_test PROPERTIES AUTOMOC ON)
    target_compile_definitions(rnet_preferences_test PRIVATE RNET_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(rnet_preferences_test PRIVATE
        rnet_qt_ui
        Qt6::Test
    )
    add_test(NAME qt_preferences COMMAND rnet_preferences_test)
    set_tests_properties(qt_preferences PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 30)
    add_executable(rnet_startup_test
        tests/startup_dialog_test.cpp
        tests/internal/startup_dialog_test/StartupDialogTest.cpp
    )
    set_target_properties(rnet_startup_test PROPERTIES AUTOMOC ON)
    target_compile_definitions(rnet_startup_test PRIVATE RNET_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(rnet_startup_test PRIVATE
        rnet_qt_ui
        Qt6::Test
    )
    add_dependencies(rnet_startup_test dfreernet)
    add_test(NAME qt_startup_warning COMMAND rnet_startup_test)
    set_tests_properties(qt_startup_warning PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
    add_executable(rnet_qt_test tests/qt_window_test.cpp tests/internal/qt_window_test/WindowTest.cpp)
    set_target_properties(rnet_qt_test PROPERTIES AUTOMOC ON)
    target_compile_definitions(rnet_qt_test PRIVATE RNET_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
    target_link_libraries(rnet_qt_test PRIVATE
        rnet_qt_ui
        Qt6::Test
    )
    add_test(NAME qt_rnet_system_logs COMMAND rnet_qt_test systemLogsMenuReadsPowerModuleEntries)
    set_tests_properties(qt_rnet_system_logs PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
    add_test(NAME qt_rnet_diagnostics COMMAND rnet_qt_test diagnosticsMenuOpensDialog)
    set_tests_properties(qt_rnet_diagnostics PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
    add_test(NAME qt_rnet_system_timers COMMAND rnet_qt_test systemTimersMenuShowsReadOnlyDialog)
    set_tests_properties(qt_rnet_system_timers PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 20)
    add_executable(rnet_distance_test
        tests/rnet_distance_test.cpp
        tests/internal/rnet_distance_test/RnetDistanceTest.cpp
    )
    set_target_properties(rnet_distance_test PROPERTIES AUTOMOC ON)
    target_link_libraries(rnet_distance_test PRIVATE
        rnet_qt_ui
        Qt6::Test
    )
    add_test(NAME qt_rnet_distance COMMAND rnet_distance_test)
    add_executable(rnet_can_send_queue_test
        tests/can_send_queue_test.cpp
        tests/internal/can_send_queue_test/CanSendQueueTest.cpp
    )
    set_target_properties(rnet_can_send_queue_test PROPERTIES AUTOMOC ON)
    target_link_libraries(rnet_can_send_queue_test PRIVATE
        rnet_qt_ui
        Qt6::Test
    )
    add_test(NAME qt_can_send_queue COMMAND rnet_can_send_queue_test)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/user-documents/CS16110708.R-net")
    add_test(NAME qt_linux_document_and_mouse COMMAND rnet_qt_test)
    set_tests_properties(qt_linux_document_and_mouse PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 60)
    endif()
  endif()
  add_executable(rnet_core_test tests/core_test.cpp)
  target_link_libraries(rnet_core_test PRIVATE rnet_core)
  add_executable(rnet_document_test tests/document_test.cpp)
  target_link_libraries(rnet_document_test PRIVATE rnet_core)
  add_executable(rnet_catalog_test tests/catalog_test.cpp)
  target_link_libraries(rnet_catalog_test PRIVATE rnet_core)
  add_executable(rnet_values_test tests/values_test.cpp)
  target_link_libraries(rnet_values_test PRIVATE rnet_core)
  add_executable(rnet_open_rnet_test tests/open_rnet_test.cpp)
  target_link_libraries(rnet_open_rnet_test PRIVATE rnet_core)
  add_executable(rnet_protocol_capture_test
      tests/protocol_capture_test.cpp
      tests/internal/protocol_capture_test/Frame.cpp
  )
  target_link_libraries(rnet_protocol_capture_test PRIVATE rnet_core)
  add_executable(rnet_can_reader_test
      tests/can_reader_test.cpp
      tests/internal/can_reader_test/Entry.cpp
      tests/internal/can_reader_test/RecordedTransport.cpp
  )
  target_link_libraries(rnet_can_reader_test PRIVATE rnet_core)
  if(NOT CMAKE_CROSSCOMPILING)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/emulator-pop-read-trace.txt")
    add_test(NAME original_can_repository_reads COMMAND rnet_can_reader_test "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/open-rnet/corpus.tsv")
    add_test(NAME open_rnet_document_corpus COMMAND rnet_open_rnet_test
      "--bundled"
      "--bundled"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/open-rnet" --verify)
    add_test(NAME open_rnet_captured_transfers COMMAND rnet_protocol_capture_test
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/open-rnet")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/user-documents/CS16110708.R-net")
    add_test(NAME original_document_values COMMAND rnet_values_test
      "--bundled"
      "--bundled"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-values-reference.bin"
      "${CMAKE_CURRENT_BINARY_DIR}/cpp-edited-values.R-net")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-reference-default.R-net")
    add_test(NAME original_document_roundtrip COMMAND rnet_document_test
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-reference-default.R-net"
      "${CMAKE_CURRENT_BINARY_DIR}/cpp-roundtrip.R-net")
    endif()
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-parameter-reference.bin")
    add_test(NAME original_parameter_comparison COMMAND rnet_catalog_test
      "--bundled"
      "--bundled"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-parameter-reference.bin"
      "${CMAKE_CURRENT_SOURCE_DIR}/tests/fixtures/original-storage-reference.bin")
    endif()
  endif()
endif()

# Native transport and offline checks; build the PE32 DLL separately with wine/build.sh.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  add_subdirectory(wine)
endif()

include(cmake/Documentation.cmake)
