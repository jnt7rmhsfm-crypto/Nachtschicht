cmake_minimum_required(VERSION 3.22)
project(Nachtbass VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "" FORCE)
endif()

option(NACHTBASS_COPY_AFTER_BUILD "Copy the plugin into the user plug-in folders after building" ON)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4
  GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Nachtbass
  COMPANY_NAME "Nachtschicht"
  BUNDLE_ID "ch.nachtschicht.bass"
  PLUGIN_MANUFACTURER_CODE Ncht
  PLUGIN_CODE Nbs1
  PRODUCT_NAME "Nachtbass"
  FORMATS VST3 AU Standalone
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD ${NACHTBASS_COPY_AFTER_BUILD})

target_sources(Nachtbass PRIVATE
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_compile_definitions(Nachtbass PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Nachtbass
  PRIVATE juce::juce_audio_utils
  PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# Shared with NACHTSCHICHT: the analog filter wrapper (../Source) and the Surge XT filter models (GPL-3.0) in ../libs
target_include_directories(Nachtbass PRIVATE
  Source
  ../Source
  ../libs/sst-filters/include
  ../libs/sst-basic-blocks/include
  ../libs/simde)
target_compile_definitions(Nachtbass PRIVATE SST_FILTERS_COMB_EXTENSION_FACTOR=1)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|i386")
  target_compile_options(Nachtbass PRIVATE -msse4.1)
endif()
