cmake_minimum_required(VERSION 3.20)
project(yierbubu_ime LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(RIME_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/librime/dist" CACHE PATH "librime dist root")
if(NOT EXISTS "${RIME_ROOT}/include/rime_api.h")
  message(FATAL_ERROR "librime not found at ${RIME_ROOT}. Run scripts/fetch_deps.ps1 first.")
endif()

# Stable output path — register/install always use build/dist
set(YIERBUBU_OUT "${CMAKE_BINARY_DIR}/dist5")

add_library(yierbubu_ime SHARED
  tsf/dllmain.cpp
  tsf/Guid.cpp
  tsf/ClassFactory.cpp
  tsf/Register.cpp
  tsf/TextService.cpp
  tsf/EditSessions.cpp
  engine/RimeEngine.cpp
  engine/Paths.cpp
  engine/PetBridge.cpp
  ui/CandidateWindow.cpp
  tsf/yierbubu_ime.def
)

target_include_directories(yierbubu_ime PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/tsf
  ${CMAKE_CURRENT_SOURCE_DIR}/engine
  ${CMAKE_CURRENT_SOURCE_DIR}/ui
  ${RIME_ROOT}/include
)

target_compile_definitions(yierbubu_ime PRIVATE
  UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX RIME_IMPORTS
)
target_link_libraries(yierbubu_ime PRIVATE
  uuid ole32 oleaut32 user32 gdi32 shell32
  "${RIME_ROOT}/lib/rime.lib"
)

set_target_properties(yierbubu_ime PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY_RELEASE "${YIERBUBU_OUT}"
  LIBRARY_OUTPUT_DIRECTORY_RELEASE "${YIERBUBU_OUT}"
  ARCHIVE_OUTPUT_DIRECTORY_RELEASE "${YIERBUBU_OUT}"
)

if(MSVC)
  target_compile_options(yierbubu_ime PRIVATE /W4 /EHsc /utf-8)
endif()

add_custom_command(TARGET yierbubu_ime POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${RIME_ROOT}/lib/rime.dll"
    "$<TARGET_FILE_DIR:yierbubu_ime>/rime.dll"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/rime_data"
    "$<TARGET_FILE_DIR:yierbubu_ime>/rime_data"
  COMMENT "Copy rime.dll and rime_data beside yierbubu_ime.dll"
)

add_executable(rime_smoke tools/rime_smoke.cpp engine/RimeEngine.cpp engine/Paths.cpp)
target_include_directories(rime_smoke PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}
  ${CMAKE_CURRENT_SOURCE_DIR}/engine
  ${RIME_ROOT}/include
)
target_compile_definitions(rime_smoke PRIVATE UNICODE _UNICODE NOMINMAX RIME_IMPORTS)
target_link_libraries(rime_smoke PRIVATE "${RIME_ROOT}/lib/rime.lib")
if(MSVC)
  target_compile_options(rime_smoke PRIVATE /W4 /EHsc /utf-8)
endif()
set_target_properties(rime_smoke PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY_RELEASE "${YIERBUBU_OUT}"
)
add_custom_command(TARGET rime_smoke POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_if_different
    "${RIME_ROOT}/lib/rime.dll"
    "$<TARGET_FILE_DIR:rime_smoke>/rime.dll"
  COMMAND ${CMAKE_COMMAND} -E copy_directory
    "${CMAKE_CURRENT_SOURCE_DIR}/rime_data"
    "$<TARGET_FILE_DIR:rime_smoke>/rime_data"
)

add_executable(register_host tools/register_host.cpp)
target_link_libraries(register_host PRIVATE ole32)
if(MSVC)
  target_compile_options(register_host PRIVATE /W4 /EHsc /utf-8)
endif()
set_target_properties(register_host PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY_RELEASE "${YIERBUBU_OUT}"
)
