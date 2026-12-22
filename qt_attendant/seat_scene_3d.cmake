find_package(Qt6 6.10 REQUIRED COMPONENTS Widgets 3DCore 3DRender 3DExtras)
if(NOT TARGET attendant_seat3d)
  add_library(attendant_seat3d STATIC
      "${CMAKE_CURRENT_LIST_DIR}/internal/seat_scene_3d/GuiTexture.cpp"
      "${CMAKE_CURRENT_LIST_DIR}/internal/seat_scene_3d/functions.cpp"
      "${CMAKE_CURRENT_LIST_DIR}/SeatModel3D.cpp"
      "${CMAKE_CURRENT_LIST_DIR}/SeatScene3D.cpp"
  )
  qt_add_resources(attendant_seat3d attendant_cad_seat
    PREFIX "/attendant"
    BASE "${CMAKE_CURRENT_LIST_DIR}/assets"
    FILES "${CMAKE_CURRENT_LIST_DIR}/assets/bgm-seat.json")
  set_target_properties(attendant_seat3d PROPERTIES AUTOMOC ON)
  target_include_directories(attendant_seat3d PUBLIC "${CMAKE_CURRENT_LIST_DIR}")
  target_link_libraries(attendant_seat3d PUBLIC
      Qt6::Widgets
      Qt6::3DCore
      Qt6::3DRender
      Qt6::3DExtras
  )
  target_compile_options(attendant_seat3d PRIVATE -Wall -Wextra -Wpedantic)
endif()
