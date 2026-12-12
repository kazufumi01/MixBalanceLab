cmake_minimum_required(VERSION 3.22)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
project(MixBalanceTests VERSION 0.1.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT JUCE_PATH)
  set(JUCE_PATH "$ENV{HOME}/Documents/jpkplugins/JUCE")
endif()
if(NOT PLUG)
  set(PLUG "${CMAKE_CURRENT_SOURCE_DIR}/..")
endif()

add_subdirectory(${JUCE_PATH} ${CMAKE_BINARY_DIR}/JUCE)

foreach(T DspTest ShotTest)
  juce_add_console_app(${T} PRODUCT_NAME ${T})
  target_include_directories(${T} PRIVATE ${PLUG}/Source ${PLUG}/ThirdParty/jpk-lab-core/src)
  target_compile_definitions(${T} PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JucePlugin_Name="MixBalanceLabTest"
    JucePlugin_Build_Standalone=0
    JUCE_MODAL_LOOPS_PERMITTED=1)
  target_link_libraries(${T} PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    juce::juce_gui_extra)
endforeach()

target_sources(DspTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/dsp_test.cpp
  ${PLUG}/Source/PluginProcessor.cpp
  ${PLUG}/Source/PluginEditor.cpp)

target_sources(ShotTest PRIVATE
  ${CMAKE_CURRENT_SOURCE_DIR}/shot_test.cpp
  ${PLUG}/Source/PluginProcessor.cpp
  ${PLUG}/Source/PluginEditor.cpp)
