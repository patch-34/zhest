cmake_minimum_required(VERSION 3.22)
project(ZhestPanelTest LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
add_subdirectory("../../../Native" native EXCLUDE_FROM_ALL)
add_executable(PanelCheck panel.cpp)
target_compile_definitions(PanelCheck PRIVATE JucePlugin_Name="P34 ZHEST"
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(PanelCheck PRIVATE ZhestImages juce::juce_audio_utils)
