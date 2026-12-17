cmake_minimum_required(VERSION 3.20)
project(AstonishiaLauncher LANGUAGES CXX)
find_package(SDL2 CONFIG REQUIRED)
find_package(Qt6 6.5 REQUIRED COMPONENTS Widgets)
add_executable(astonishia-launcher tools/launcher.cpp)
target_compile_features(astonishia-launcher PRIVATE cxx_std_20)
target_include_directories(astonishia-launcher PRIVATE
  ../toolchain/psprism/runtime/src/host)
target_link_libraries(astonishia-launcher PRIVATE Qt6::Widgets SDL2::SDL2)
if(WIN32)
  set_target_properties(astonishia-launcher PROPERTIES WIN32_EXECUTABLE TRUE)
  set(output windows)
else()
  set(output linux)
  find_package(ZLIB REQUIRED)
  add_executable(unpack-cso tools/unpack-cso.cpp)
  target_link_libraries(unpack-cso PRIVATE Qt6::Core ZLIB::ZLIB)
  set_target_properties(unpack-cso PROPERTIES RUNTIME_OUTPUT_DIRECTORY
    "${CMAKE_CURRENT_SOURCE_DIR}/../build/linux/.support/bin")
endif()
set_target_properties(astonishia-launcher PROPERTIES
  OUTPUT_NAME "Astonishia Launcher"
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../build/${output}")
