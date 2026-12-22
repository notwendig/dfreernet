include_guard(GLOBAL)
include("${CMAKE_CURRENT_LIST_DIR}/seat_scene_3d.cmake")
set(BGM_UI_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}")
add_library(bgm_ui_controller STATIC "${BGM_UI_SOURCE_DIR}/bgm_ui_controller.hpp")
set_target_properties(bgm_ui_controller PROPERTIES AUTOMOC ON)
target_include_directories(bgm_ui_controller PUBLIC "${BGM_UI_SOURCE_DIR}")
target_link_libraries(bgm_ui_controller PUBLIC Qt6::Core)
qt6_wrap_ui(BGM_UI_HEADERS "${BGM_UI_SOURCE_DIR}/attendant_window.ui"
  "${BGM_UI_SOURCE_DIR}/preferences_dialog.ui" "${BGM_UI_SOURCE_DIR}/seat_panel.ui")
add_library(attendant_ui STATIC
  "${BGM_UI_SOURCE_DIR}/app_icon.cpp"
  "${BGM_UI_SOURCE_DIR}/tray_controller.cpp"
  "${BGM_UI_SOURCE_DIR}/joystick_view.cpp" "${BGM_UI_SOURCE_DIR}/seat_view.cpp"
  "${BGM_UI_SOURCE_DIR}/seat_panel.cpp" "${BGM_UI_SOURCE_DIR}/hotkey_button.cpp"
  "${BGM_UI_SOURCE_DIR}/cjsm_softkey.cpp" "${BGM_UI_SOURCE_DIR}/battery_gauge.cpp"
  "${BGM_UI_SOURCE_DIR}/attendant_window.cpp" "${BGM_UI_SOURCE_DIR}/seating_navigation.cpp"
  "${BGM_UI_SOURCE_DIR}/seating_selection.cpp" ${BGM_UI_HEADERS})
set_target_properties(attendant_ui PROPERTIES AUTOMOC ON)
target_include_directories(attendant_ui PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(attendant_ui PUBLIC bgm_ui_controller attendant_seat3d Qt6::Widgets)
target_compile_options(attendant_ui PRIVATE -Wall -Wextra -Wpedantic)
