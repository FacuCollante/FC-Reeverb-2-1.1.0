cmake_minimum_required(VERSION 3.22)
project(FCReeverb2 VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(FCReeverb2
    PRODUCT_NAME "FC Reeverb 2"
    COMPANY_NAME "MiEstudio"
    PLUGIN_MANUFACTURER_CODE Mies
    PLUGIN_CODE Fcr2
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Reverb)
target_sources(FCReeverb2 PRIVATE src/Plugin.cpp)
target_compile_definitions(FCReeverb2 PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(FCReeverb2 PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
