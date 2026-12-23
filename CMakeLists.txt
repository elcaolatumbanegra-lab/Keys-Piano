cmake_minimum_required(VERSION 3.22)
project(KeysPiano VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(KeysPiano PRODUCT_NAME "KEYS PIANO" COMPANY_NAME "KEYS PIANO" FORMATS VST3
  IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE VST3_CATEGORIES Instrument Synth
  PLUGIN_MANUFACTURER_CODE Kpno PLUGIN_CODE Kp01)
juce_add_binary_data(KeysAssets SOURCES Assets/Keys_Piano.png)
target_sources(KeysPiano PRIVATE Source/Plugin.cpp)
target_compile_definitions(KeysPiano PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(KeysPiano PRIVATE KeysAssets juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
