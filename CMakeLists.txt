cmake_minimum_required(VERSION 3.22)

# macOS 11 (Big Sur) on Intel is the minimum; build universal (x86_64 + arm64).
# No -march flags anywhere: the DSP is scalar C++ and runs on any x86-64 (no AVX2 needed).
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "macOS architectures")
endif()
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")  # static CRT: no VC++ redist needed
endif()
project(VacLead VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# ---- Core engine (no JUCE dependency, unit-testable) ----
add_library(vaclead_engine STATIC
    Source/engine/Params.cpp
    Source/engine/Engine.cpp
    Source/engine/Presets.cpp)
target_include_directories(vaclead_engine PUBLIC Source/engine)
set_target_properties(vaclead_engine PROPERTIES POSITION_INDEPENDENT_CODE ON)

option(VACLEAD_BUILD_TESTS "Build engine tests" ON)
if(VACLEAD_BUILD_TESTS)
    add_executable(vaclead_tests tests/EngineTests.cpp)
    target_link_libraries(vaclead_tests PRIVATE vaclead_engine)
    enable_testing()
    add_test(NAME engine COMMAND vaclead_tests)
endif()

option(VACLEAD_BUILD_PLUGIN "Build the JUCE plugin" ON)
if(NOT VACLEAD_BUILD_PLUGIN)
    return()
endif()

# ---- JUCE ----
set(JUCE_DIR "" CACHE PATH "Path to a local JUCE checkout (optional)")
if(JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(VACLEAD_PLUGIN_SOURCES
    Source/plugin/PluginProcessor.cpp
    Source/plugin/PluginEditor.cpp
    Source/plugin/Themes.cpp)

set(VACLEAD_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND VACLEAD_FORMATS AU)
endif()

# Instrument: the swooping rave lead.
juce_add_plugin(VacLead
    COMPANY_NAME "Vac Lead Audio"
    PLUGIN_MANUFACTURER_CODE Vacl
    PLUGIN_CODE Vac1
    FORMATS ${VACLEAD_FORMATS}
    PRODUCT_NAME "Vac Lead"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Synth
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)
target_sources(VacLead PRIVATE ${VACLEAD_PLUGIN_SOURCES})
target_compile_definitions(VacLead PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(VacLead
    PRIVATE
        vaclead_engine
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- UI snapshot + plugin smoke test (renders the editor to PNG for docs; not shipped) ----
option(VACLEAD_BUILD_SNAPSHOT "Build the UI snapshot / smoke-test tool" OFF)
if(VACLEAD_BUILD_SNAPSHOT)
    juce_add_console_app(VacLeadSnapshot PRODUCT_NAME "VacLeadSnapshot")
    target_sources(VacLeadSnapshot PRIVATE tools/Snapshot.cpp ${VACLEAD_PLUGIN_SOURCES})
    target_compile_definitions(VacLeadSnapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
        JucePlugin_Name="Vac Lead" JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(VacLeadSnapshot PRIVATE vaclead_engine juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
