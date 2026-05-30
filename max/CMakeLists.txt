cmake_minimum_required(VERSION 3.19)

project(useless_taper_max_external LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build universal macOS external" FORCE)

if(NOT DEFINED MAX_SDK_PATH)
  message(FATAL_ERROR "Set MAX_SDK_PATH to a local Cycling '74 max-sdk checkout.")
endif()

set(MAX_SDK_PATH "${MAX_SDK_PATH}" CACHE PATH "Path to Cycling '74 max-sdk")
set(C74_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/externals" CACHE PATH "Local Max external output directory")

list(APPEND CMAKE_MODULE_PATH "${MAX_SDK_PATH}/source/max-sdk-base/script")

include("${MAX_SDK_PATH}/source/max-sdk-base/script/max-pretarget.cmake")
set(max_EXTERN_OUTPUT_NAME "useless.taper~" CACHE STRING "The name to give to the external output file/directory" FORCE)

include_directories(
  "${MAX_SDK_PATH}/source/max-sdk-base/c74support"
  "${MAX_SDK_PATH}/source/max-sdk-base/c74support/max-includes"
  "${MAX_SDK_PATH}/source/max-sdk-base/c74support/msp-includes"
  "${CMAKE_CURRENT_LIST_DIR}/../include"
  "${CMAKE_CURRENT_LIST_DIR}/../vendor/miniaudio"
)

add_library(max MODULE
  "${CMAKE_CURRENT_LIST_DIR}/externals/useless_taper_tilde.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/audio_file.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/analog/tape_path.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/analog/transport_motor.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/engine.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/engine_controller.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/engine_transport.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/engine_loop.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/engine_edit.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/engine_record.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/engine_snapshot_builder.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/engine_transfer.cpp"
  "${CMAKE_CURRENT_LIST_DIR}/../src/useless_taper_core/project_serializer.cpp"
)

target_compile_options(max PRIVATE
  $<$<CXX_COMPILER_ID:AppleClang,Clang,GNU>:-Wall -Wextra -Werror>
  $<$<CXX_COMPILER_ID:AppleClang,Clang>:-Wno-cast-function-type-mismatch>
)

set_target_properties(max PROPERTIES
  PREFIX ""
  OUTPUT_NAME "useless.taper~"
)

include("${MAX_SDK_PATH}/source/max-sdk-base/script/max-posttarget.cmake")
