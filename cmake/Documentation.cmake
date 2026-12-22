# API documentation is opt-in for normal builds and mandatory for release checks.
find_package(Doxygen 1.9 QUIET)
if(Doxygen_FOUND)
  add_custom_target(doxygen
    COMMAND "${DOXYGEN_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Generating documented C++ interfaces"
    VERBATIM)
endif()
if(Doxygen_FOUND)
  find_package(Python3 REQUIRED COMPONENTS Interpreter)
  add_custom_target(check_cpp_structure
    COMMAND "${Python3_EXECUTABLE}" "${CMAKE_CURRENT_SOURCE_DIR}/scripts/check_cpp_structure.py"
      --root "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS doxygen
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Checking class files and documented method placement"
    VERBATIM)
endif()
