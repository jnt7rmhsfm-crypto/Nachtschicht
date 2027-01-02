cmake_minimum_required(VERSION 3.22)
project(NachtbassStudio VERSION 0.2.1)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(APPLE)
  set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "" FORCE)
endif()
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

option(NB2_OWN_FILTER "Use the own filter instead of sst-filters (GPL-3.0)" OFF)
option(NB2_PLUGIN "Build the plugin (needs JUCE)" ON)

# The sound core has no JUCE in it: plugin and tests use the same code.
add_library(nb2core INTERFACE)
target_include_directories(nb2core INTERFACE core)
if(NB2_OWN_FILTER)
  target_compile_definitions(nb2core INTERFACE NB2_OWN_FILTER=1)
endif()
add_library(nb2sst INTERFACE)
target_include_directories(nb2sst INTERFACE ../Source)
target_include_directories(nb2sst SYSTEM INTERFACE ../libs/sst-filters/include ../libs/sst-basic-blocks/include ../libs/simde)
target_compile_definitions(nb2sst INTERFACE SST_FILTERS_COMB_EXTENSION_FACTOR=1)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64|i386")
  target_compile_options(nb2sst INTERFACE -msse4.1)
endif()

enable_testing()
add_executable(nb2_core_tests tests/core_tests.cpp)
target_include_directories(nb2_core_tests PRIVATE ../bass/Source)        # v5 presets as reference, read only
find_package(Threads REQUIRED)
target_link_libraries(nb2_core_tests PRIVATE nb2core nb2sst Threads::Threads)
add_test(NAME core COMMAND nb2_core_tests)
add_executable(nb2_bench tools/bench.cpp)                                 # reference test bench, see docs/TESTBENCH.md
target_link_libraries(nb2_bench PRIVATE nb2core nb2sst)
add_executable(nb2_render tools/render.cpp)                               # offline: level match and blind test
target_link_libraries(nb2_render PRIVATE nb2core nb2sst)

if(NB2_PLUGIN)
  include(FetchContent)
  FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
  FetchContent_MakeAvailable(JUCE)

  # Own name, plugin code and bundle ID: installs beside Nachtbass v4 and v5 (Nbs1, ch.nachtschicht.bass).
  juce_add_plugin(NachtbassStudio
    COMPANY_NAME "Nachtschicht"
    BUNDLE_ID "ch.nachtschicht.nachtbass-studio"
    PLUGIN_MANUFACTURER_CODE Ncht
    PLUGIN_CODE Nbs2
    PRODUCT_NAME "Nachtbass Studio"
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice
    COPY_PLUGIN_AFTER_BUILD OFF)
  target_sources(NachtbassStudio PRIVATE plugin/Processor.cpp)
  target_compile_definitions(NachtbassStudio PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
  target_link_libraries(NachtbassStudio
    PRIVATE juce::juce_audio_utils nb2core $<$<NOT:$<BOOL:${NB2_OWN_FILTER}>>:nb2sst>
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

  juce_add_console_app(nb2_plugin_tests PRODUCT_NAME "nb2_plugin_tests")
  target_sources(nb2_plugin_tests PRIVATE tests/plugin_tests.cpp)
  target_compile_definitions(nb2_plugin_tests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1 JUCE_PLUGINHOST_VST3=1 JUCE_PLUGINHOST_AU=1)
  target_link_libraries(nb2_plugin_tests PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
  add_test(NAME plugin COMMAND nb2_plugin_tests $<TARGET_PROPERTY:NachtbassStudio_VST3,JUCE_PLUGIN_ARTEFACT_FILE>)
endif()
