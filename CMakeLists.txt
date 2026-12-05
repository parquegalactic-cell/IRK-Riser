cmake_minimum_required(VERSION 3.22)
project(IRK_Riser VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>" CACHE STRING "")
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "")
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(IRKRiser
  COMPANY_NAME "IRK.STUDIOS"
  PLUGIN_MANUFACTURER_CODE Irks
  PLUGIN_CODE Irkr
  FORMATS VST3 Standalone
  PRODUCT_NAME "IRK Riser"
  VST3_CATEGORIES Fx
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(IRKAssets SOURCES Source/assets/irk_logo.png)

juce_generate_juce_header(IRKRiser)

target_sources(IRKRiser PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_compile_definitions(IRKRiser PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(IRKRiser
  PRIVATE
    IRKAssets
    juce::juce_audio_utils
    juce::juce_dsp
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags)

# Offline test of the DSP engine (no JUCE needed):  cmake --build . --target engine_test
add_executable(engine_test tests/engine_test.cpp)
set_target_properties(engine_test PROPERTIES EXCLUDE_FROM_ALL TRUE)
