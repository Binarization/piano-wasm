cmake_minimum_required(VERSION 3.20)
project(vital_wasm LANGUAGES C CXX)

if(NOT EMSCRIPTEN)
  message(FATAL_ERROR "This toolchain expects to be run with emcmake/emsdk (EMSCRIPTEN variable not set)")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(VITAL_ROOT "${CMAKE_SOURCE_DIR}/../vital" CACHE PATH "Path to Vital source root (vendored subset)")

message(STATUS "Building with Vital engine bridge")

# -----------------------------------------------------------------------------
# Vital Pure WASM Target
# -----------------------------------------------------------------------------
add_executable(vital_wasm
  bridge_vital.cpp
  synth_base_minimal.cpp
  load_save_stubs.cpp
  ${VITAL_ROOT}/src/unity_build/synthesis.cpp
  ${VITAL_ROOT}/src/common/synth_parameters.cpp
  ${VITAL_ROOT}/src/common/synth_types.cpp
  ${VITAL_ROOT}/src/common/tuning.cpp
  ${VITAL_ROOT}/src/common/line_generator.cpp
  ${VITAL_ROOT}/src/common/wavetable/wavetable_creator.cpp
  ${VITAL_ROOT}/src/common/wavetable/wavetable_group.cpp
  ${VITAL_ROOT}/src/common/wavetable/wavetable_component.cpp
  ${VITAL_ROOT}/src/common/wavetable/wavetable_component_factory.cpp
  ${VITAL_ROOT}/src/common/wavetable/wavetable_keyframe.cpp
  ${VITAL_ROOT}/src/common/wavetable/wave_source.cpp
  ${VITAL_ROOT}/src/common/wavetable/wave_line_source.cpp
  ${VITAL_ROOT}/src/common/wavetable/file_source.cpp
  ${VITAL_ROOT}/src/common/wavetable/shepard_tone_source.cpp
  ${VITAL_ROOT}/src/common/wavetable/phase_modifier.cpp
  ${VITAL_ROOT}/src/common/wavetable/wave_fold_modifier.cpp
  ${VITAL_ROOT}/src/common/wavetable/wave_warp_modifier.cpp
  ${VITAL_ROOT}/src/common/wavetable/wave_window_modifier.cpp
  ${VITAL_ROOT}/src/common/wavetable/slew_limit_modifier.cpp
  ${VITAL_ROOT}/src/common/wavetable/frequency_filter_modifier.cpp
  ${VITAL_ROOT}/src/common/wavetable/pitch_detector.cpp
)

target_compile_definitions(vital_wasm PRIVATE
  VITAL_WASM=1
  JUCE_WASM=1
  VITAL_SSE2=1
  __SSE2__=1
  __SSE__=1
  JSON_NOEXCEPTION=1
)

target_compile_options(vital_wasm PRIVATE -msimd128 -msse -msse2)
target_link_options(vital_wasm PRIVATE -msimd128 -msse -msse2)

target_include_directories(vital_wasm PRIVATE
  "${VITAL_ROOT}/src"
  "${VITAL_ROOT}/src/synthesis"
  "${VITAL_ROOT}/src/synthesis/framework"
  "${VITAL_ROOT}/src/synthesis/filters"
  "${VITAL_ROOT}/src/synthesis/effects"
  "${VITAL_ROOT}/src/synthesis/effects_engine"
  "${VITAL_ROOT}/src/synthesis/lookups"
  "${VITAL_ROOT}/src/synthesis/modulators"
  "${VITAL_ROOT}/src/synthesis/modules"
  "${VITAL_ROOT}/src/synthesis/producers"
  "${VITAL_ROOT}/src/synthesis/synth_engine"
  "${VITAL_ROOT}/src/synthesis/utilities"
  "${VITAL_ROOT}/src/common"
  "${VITAL_ROOT}/src/common/wavetable"
  "${VITAL_ROOT}/third_party"
  "${VITAL_ROOT}/third_party/json"
  "${CMAKE_SOURCE_DIR}"
)

# Optimized Emscripten flags for maximum performance
target_compile_options(vital_wasm PRIVATE
  -fno-exceptions
  -fno-rtti
  -O3
  -ffast-math
  -flto
  -ffunction-sections
  -fdata-sections
)

target_link_options(vital_wasm PRIVATE
  -sALLOW_MEMORY_GROWTH=1
  -sSTACK_SIZE=5242880 # 5MB stack size
  -sINITIAL_MEMORY=33554432 # 32MB initial memory
  -sMAXIMUM_MEMORY=536870912 # 512MB maximum memory
  -sMODULARIZE=1
  -sEXPORT_NAME=VitalModule
  -sEXPORT_ES6=1
  -sUSE_ES6_IMPORT_META=1
  -sENVIRONMENT=web,worker
  -sEXPORTED_FUNCTIONS=[_init,_init_with_preset,_load_preset,_note_on,_note_off,_render,_set_volume,_malloc,_free]
  -sEXPORTED_RUNTIME_METHODS=['cwrap','getValue','setValue','HEAPF32','HEAPU8','stringToUTF8','UTF8ToString']
  -sSINGLE_FILE=1
  -sNO_FILESYSTEM=1
  -O3
  -flto
  --gc-sections
  --no-entry
)

set_target_properties(vital_wasm PROPERTIES
  RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/../dist"
  OUTPUT_NAME "piano"
)
