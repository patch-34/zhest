cmake_minimum_required(VERSION 3.22)
project(ZhestLab VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(POLICY CMP0135)
    cmake_policy(SET CMP0135 NEW)
endif()
include(FetchContent)
FetchContent_Declare(JUCE URL https://github.com/juce-framework/JUCE/archive/29396c22c93392d6738e021b83196283d6e4d850.tar.gz)
FetchContent_MakeAvailable(JUCE)
FetchContent_Declare(clapext GIT_REPOSITORY https://github.com/free-audio/clap-juce-extensions.git
    GIT_TAG b37119e4ddf7da3cc386370ae51831c6b37c0333 GIT_SUBMODULES_RECURSE TRUE)
FetchContent_MakeAvailable(clapext)
juce_add_plugin(ZhestLab COMPANY_NAME "patch34" BUNDLE_ID "com.patch34.zhest.lab"
    IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE
    PLUGIN_MANUFACTURER_CODE Ptch PLUGIN_CODE Zlab
    FORMATS VST3 PRODUCT_NAME "P34 ZHEST Lab" COPY_PLUGIN_AFTER_BUILD FALSE)
juce_add_binary_data(LabImages SOURCES ../../ZHEST/board.png ../../ZHEST/radio.png ../../ZHEST/deck.png)
target_sources(ZhestLab PRIVATE ../Plugin.cpp ../Panel.h ../Engine.h ../FailingCell.h)
target_compile_definitions(ZhestLab PUBLIC ZHEST_DYING_VOICES=1 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ZhestLab PRIVATE LabImages juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
clap_juce_extensions_plugin(TARGET ZhestLab CLAP_ID "com.patch34.zhest.lab"
    CLAP_FEATURES instrument synthesizer)
