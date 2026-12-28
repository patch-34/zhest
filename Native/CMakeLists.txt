cmake_minimum_required(VERSION 3.22)
project(ZhestMac VERSION 0.3.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
include(FetchContent)
FetchContent_Declare(JUCE URL https://github.com/juce-framework/JUCE/archive/29396c22c93392d6738e021b83196283d6e4d850.tar.gz)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Zhest
    COMPANY_NAME "patch34"
    BUNDLE_ID "com.patch34.zhest"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Ptch PLUGIN_CODE Zhst
    FORMATS AU VST3 VST3_CATEGORIES Instrument Synth
    PRODUCT_NAME "P34 ZHEST" COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(ZhestImages SOURCES
    ../ZHEST/board.png ../ZHEST/radio.png ../ZHEST/deck.png)
set_target_properties(ZhestImages PROPERTIES POSITION_INDEPENDENT_CODE TRUE)
target_sources(Zhest PRIVATE Plugin.cpp Panel.h)
target_compile_definitions(Zhest PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Zhest PRIVATE ZhestImages juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
add_executable(CheckEngine Tests.cpp)
