cmake_minimum_required(VERSION 3.22)
project(rnet_bgm VERSION 2.0.2 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(CTest)
# The Linux and Android client compile the same BGM view and BLE transport.
add_subdirectory("../qt_bgm_remote" qt_bgm_remote)
