cmake_minimum_required(VERSION 3.22)
project(ModularRegression LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
file(TO_CMAKE_PATH "${JUCE_SOURCE}" JUCE_SOURCE)
file(TO_CMAKE_PATH "${BASE_SOURCE}" BASE_SOURCE)
file(TO_CMAKE_PATH "${CURRENT_SOURCE}" CURRENT_SOURCE)
add_compile_definitions(JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1 JUCE_STANDALONE_APPLICATION=1
 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
 JUCE_VST3_CAN_REPLACE_VST2=0 FMT_HEADER_ONLY=1 SIMDE_UNAVAILABLE=1 _USE_MATH_DEFINES=1)
if(MSVC)
 add_compile_options(/utf-8 /Zc:__cplusplus)
 add_link_options(/STACK:8388608)
endif()
add_subdirectory("${JUCE_SOURCE}" "${CMAKE_BINARY_DIR}/JUCE")
file(WRITE "${CMAKE_BINARY_DIR}/runtime.cpp" "int modularRegressionRuntime = 0;\n")
add_library(regression_juce STATIC "${CMAKE_BINARY_DIR}/runtime.cpp")
target_link_libraries(regression_juce PRIVATE juce::juce_audio_utils)
foreach(version before after)
 if(version STREQUAL "before")
  set(root "${BASE_SOURCE}")
 else()
  set(root "${CURRENT_SOURCE}")
 endif()
 add_executable(probe_${version} probe.cpp "${root}/plugin/PluginProcessor.cpp"
  "${root}/third_party/kinetakt/ui.cpp" "${root}/third_party/kinetakt/sequence_helpers.cpp"
  "${root}/third_party/kinetakt/sequence_facade.cpp" "${root}/third_party/rmc/Core/Params.cpp"
  "${root}/third_party/rmc/Engine/ToneEngine.cpp" "${root}/third_party/rmc/DSP/Wavetables.cpp"
  "${root}/third_party/rmc/TonePresets.cpp")
 if(EXISTS "${root}/third_party/rmc/ZcrPresets.cpp")
  target_sources(probe_${version} PRIVATE "${root}/third_party/rmc/ZcrPresets.cpp")
 endif()
 target_include_directories(probe_${version} PRIVATE "${JUCE_SOURCE}/modules"
  "${root}/plugin" "${root}/src" "${root}/third_party/rmc" "${root}/third_party/surge/include")
 target_link_libraries(probe_${version} PRIVATE regression_juce)
 if(MSVC)
  set_source_files_properties("${root}/third_party/kinetakt/ui.cpp"
   PROPERTIES COMPILE_OPTIONS /Zc:char8_t-)
 endif()
endforeach()
