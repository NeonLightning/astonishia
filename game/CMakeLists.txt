cmake_minimum_required(VERSION 3.20)
project(astonishia LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB PSPRECOMP_NATIVE_UNITY CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/src/generated/native_unity_*.cpp")
if(PSPRECOMP_NATIVE_UNITY)
  set(PSPRECOMP_GENERATED ${PSPRECOMP_NATIVE_UNITY}
    src/generated/dispatch.cpp)
else()
  file(GLOB PSPRECOMP_FUNCTIONS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/generated/func_*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/generated/shard_*.cpp")
  set(PSPRECOMP_GENERATED ${PSPRECOMP_FUNCTIONS}
    src/generated/dispatch.cpp)
endif()
file(GLOB PSPRECOMP_PATCHES CONFIGURE_DEPENDS
  "${CMAKE_CURRENT_SOURCE_DIR}/patches/*.cpp")

if(WIN32)
  set(PSPRECOMP_PLATFORM
    platform/windows/main.cpp
    platform/windows/platform.cpp)
elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  # Keep PSPrism output intact. Resolve resources beside the public executable.
  file(READ "platform/macos/main.cpp" entry)
  string(REPLACE "const auto resources = executable.parent_path();"
    "const auto resources = executable.parent_path() / \".support\";"
    entry "${entry}")
  file(CONFIGURE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/linux_main.cpp"
    CONTENT "${entry}" @ONLY)
  set(PSPRECOMP_PLATFORM
    "${CMAKE_CURRENT_BINARY_DIR}/linux_main.cpp"
    platform/macos/platform.cpp)
elseif(APPLE)
  set(PSPRECOMP_PLATFORM
    platform/macos/main.cpp
    platform/macos/platform.cpp)
else()
  message(FATAL_ERROR "No native platform adapter for ${CMAKE_SYSTEM_NAME}")
endif()

add_subdirectory(runtime)
add_executable(astonishia
  ${PSPRECOMP_GENERATED}
  ${PSPRECOMP_PATCHES}
  ${PSPRECOMP_PLATFORM})
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  set_target_properties(astonishia PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../..")
endif()
target_include_directories(astonishia PRIVATE
  . include src/generated patches platform platform/linux)
target_link_libraries(astonishia PRIVATE RengokuRuntime)
if(WIN32)
  set_target_properties(astonishia PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
if(MSVC)
  target_compile_options(astonishia PRIVATE /W4 /EHsc /permissive-)
  target_compile_definitions(astonishia PRIVATE _CRT_SECURE_NO_WARNINGS)
  if(WIN32)
    target_link_options(astonishia PRIVATE /ENTRY:mainCRTStartup)
  endif()
else()
  target_compile_options(astonishia PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(APPLE)
  set(PSPRECOMP_RESOURCES
    ${CMAKE_CURRENT_SOURCE_DIR}/src/generated/guest_image.bin
    ${CMAKE_CURRENT_SOURCE_DIR}/src/generated/relocations.bin)
  set_source_files_properties(${PSPRECOMP_RESOURCES} PROPERTIES
    MACOSX_PACKAGE_LOCATION Resources)
  target_sources(astonishia PRIVATE ${PSPRECOMP_RESOURCES})
  set_target_properties(astonishia PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "Astonishia Story"
    MACOSX_BUNDLE_GUI_IDENTIFIER dev.psprecomp.astonishia)
else()
  add_custom_command(TARGET astonishia POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${CMAKE_CURRENT_SOURCE_DIR}/src/generated/guest_image.bin
      $<TARGET_FILE_DIR:astonishia>/.support/
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${CMAKE_CURRENT_SOURCE_DIR}/src/generated/relocations.bin
      $<TARGET_FILE_DIR:astonishia>/.support/)
endif()

rengoku_runtime_deploy(astonishia)

target_link_libraries(RengokuRuntime PUBLIC SDL2_image SDL2_ttf)
