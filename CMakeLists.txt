cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
endif()
project(MixBalanceLab VERSION 0.3.10)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(MSVC)
  add_compile_options(/utf-8 /bigobj)
endif()

# local JUCE: -DJUCE_PATH=/path/to/JUCE (default: ~/Documents/jpkplugins/JUCE if present); otherwise fetched from GitHub (Windows CI)
if(NOT JUCE_PATH AND EXISTS "$ENV{HOME}/Documents/jpkplugins/JUCE")
  set(JUCE_PATH "$ENV{HOME}/Documents/jpkplugins/JUCE")
endif()
if(JUCE_PATH)
  add_subdirectory(${JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 9.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

option(MBL_COPY_AFTER_BUILD "Copy built plugin bundles to user audio plug-in folders" ${APPLE})

if(APPLE)
  set(MBL_FORMATS AU VST3 Standalone)
else()
  set(MBL_FORMATS VST3 Standalone)
endif()

juce_add_plugin(MixBalanceLab
  COMPANY_NAME "JPK"
  PLUGIN_MANUFACTURER_CODE Jpkl
  PLUGIN_CODE Ms60
  FORMATS ${MBL_FORMATS}
  PRODUCT_NAME "MSN060 Balance"
  PLUGIN_NAME "MSN060 Balance"
  BUNDLE_ID com.jpk.msn060
  IS_SYNTH FALSE
  NEEDS_MIDI_INPUT FALSE
  NEEDS_MIDI_OUTPUT FALSE
  AU_MAIN_TYPE kAudioUnitType_Effect
  VST3_CATEGORIES Fx Analyzer
  COPY_PLUGIN_AFTER_BUILD ${MBL_COPY_AFTER_BUILD})

target_sources(MixBalanceLab PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

# jpk-lab-core (shared code, synced by jpk-lab-core/tools/vendor.sh; do not edit the copy)
target_include_directories(MixBalanceLab PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ThirdParty/jpk-lab-core/src)

target_compile_definitions(MixBalanceLab PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(MixBalanceLab
  PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)
