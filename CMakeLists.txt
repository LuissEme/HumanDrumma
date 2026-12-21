cmake_minimum_required(VERSION 3.22)

# Deben ir ANTES de project()
if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
endif()
if(MSVC)
    # Runtime estatico: el plugin no necesita el VC++ Redistributable
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

project(HumanDrumma VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(HD_COPY_AFTER_BUILD "Copiar el VST3 a la carpeta de plugins tras compilar" OFF)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(HumanDrumma
    COMPANY_NAME                "LuissEme"
    PLUGIN_MANUFACTURER_CODE    Lsem
    PLUGIN_CODE                 Hdrm
    FORMATS                     VST3
    PRODUCT_NAME                "HumanDrumma"
    DESCRIPTION                 "Generador de bateria MIDI a partir de audio (estilo Bandmate)"
    # Instrumento VST3 sin samples propios: audio en silencio y MIDI hacia SoloDrum 2
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           TRUE
    PRODUCES_MIDI_OUTPUT        TRUE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES             Instrument
    COPY_PLUGIN_AFTER_BUILD     ${HD_COPY_AFTER_BUILD})

target_sources(HumanDrumma PRIVATE
    Source/Styles.cpp
    Source/AudioAnalyzer.cpp
    Source/PatternGenerator.cpp
    Source/GeminiClient.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

if(MSVC)
    target_compile_options(HumanDrumma PRIVATE /utf-8)
endif()

target_compile_definitions(HumanDrumma PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_MP3AUDIOFORMAT=1
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(HumanDrumma
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags)
