cmake_minimum_required(VERSION 3.22)
project(Nachtschicht VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "" FORCE)
endif()

option(NACHTSCHICHT_COPY_AFTER_BUILD "Copy the plugin into the user plug-in folders after building" ON)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Nachtschicht
  COMPANY_NAME "Nachtschicht"
  BUNDLE_ID "ch.nachtschicht.synth"
  PLUGIN_MANUFACTURER_CODE Ncht
  PLUGIN_CODE Nsy1
  PRODUCT_NAME "Nachtschicht"
  FORMATS VST3 AU Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD ${NACHTSCHICHT_COPY_AFTER_BUILD})

target_sources(Nachtschicht PRIVATE
  Source/Params.cpp
  Source/Generator.cpp
  Source/Voice.cpp
  Source/Engine.cpp
  Source/Presets.cpp
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_compile_definitions(Nachtschicht PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Nachtschicht
  PRIVATE juce::juce_audio_utils juce::juce_dsp
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Analog filter models from the Surge Synth Team (GPL-3.0), vendored in libs/
target_include_directories(Nachtschicht PRIVATE
  libs/sst-filters/include
  libs/sst-basic-blocks/include
  libs/simde)
target_compile_definitions(Nachtschicht PRIVATE SST_FILTERS_COMB_EXTENSION_FACTOR=1)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|i386")
  target_compile_options(Nachtschicht PRIVATE -msse4.1)
endif()
