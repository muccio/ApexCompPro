cmake_minimum_required(VERSION 3.22)

project(ApexCompPro VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# macOS Universal Binary support (Apple Silicon + Intel)
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Build universal macOS binaries")
    endif()
endif()

# Fetch JUCE 8 automatically if not provided locally via -DJUCE_DIR=...
include(FetchContent)
if(DEFINED JUCE_DIR AND EXISTS "${JUCE_DIR}/CMakeLists.txt")
    add_subdirectory("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE")
else()
    FetchContent_Declare(
        JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.6
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(JUCE)
endif()

# Choose plugin formats per platform
set(APEX_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND APEX_FORMATS AU)
endif()

juce_add_plugin(ApexCompPro
    COMPANY_NAME "ApexAudio"
    COMPANY_WEBSITE "https://apexaudio.example"
    COMPANY_EMAIL "support@apexaudio.example"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE ApxA
    PLUGIN_CODE ApxC
    FORMATS ${APEX_FORMATS}
    PRODUCT_NAME "ApexComp Pro"
    VST3_CATEGORIES "Fx" "Dynamics"
    AU_MAIN_TYPE kAudioUnitType_Effect
)

target_sources(ApexCompPro
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
)

target_include_directories(ApexCompPro
    PRIVATE
        Source
        Source/DSP
        Source/UI
)

target_compile_definitions(ApexCompPro
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(ApexCompPro
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

if(MSVC)
    target_compile_options(ApexCompPro PRIVATE /O2 /fp:fast)
else()
    target_compile_options(ApexCompPro PRIVATE $<$<CONFIG:Release>:-O3>)
endif()

# Standalone DSP verification test binary (no GUI/audio device required)
option(APEX_BUILD_TESTS "Build standalone DSP verification tests" ON)
if(APEX_BUILD_TESTS)
    add_executable(ApexCompDspTests Tests/DspVerificationTests.cpp)
    target_include_directories(ApexCompDspTests PRIVATE Source Source/DSP)
    target_link_libraries(ApexCompDspTests PRIVATE juce::juce_audio_processors juce::juce_dsp)
    target_compile_definitions(ApexCompDspTests PRIVATE JUCE_STANDALONE_APPLICATION=1 JUCE_USE_CURL=0 JUCE_WEB_BROWSER=0)
endif()
