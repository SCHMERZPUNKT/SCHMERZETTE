# SCHMERZETTE: a cassette-style tape effect (VST3), built on JUCE 7.0.8.
#
# Build:
#   cmake -S . -B build -DJUCE_DIR=$HOME/Code/JUCE-7.0.8
#   cmake --build build --config Release
# JUCE 7.0.8 needs a one-line patch to compile against recent macOS SDKs (CGWindowListCreateImage was removed).

cmake_minimum_required (VERSION 3.22)
set (CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "Minimum macOS version")
# The version is set here and nowhere else: the plugin bundle, the host's plugin list and the tests all read it from this line.
# Releasing: see "Releasing" in README.md.
project (SCHMERZETTE VERSION 0.1.0)

set (CMAKE_CXX_STANDARD 17)
set (CMAKE_CXX_STANDARD_REQUIRED ON)
set (CMAKE_CXX_EXTENSIONS OFF)

set (JUCE_DIR "$ENV{HOME}/Code/JUCE-7.0.8" CACHE PATH "Path to a JUCE 7.0.8 checkout (the directory that contains modules/)")
add_subdirectory ("${JUCE_DIR}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)

option (SCHMERZETTE_AU "Also build the Audio Unit format (VST3 only by default)" OFF)
set (SCHMERZETTE_FORMATS VST3)
if (SCHMERZETTE_AU)
    list (APPEND SCHMERZETTE_FORMATS AU)
endif()

# Identifiers: JUCE derives the VST3 class IDs from the two four-character codes below.
juce_add_plugin (SCHMERZETTE
    COMPANY_NAME                "SCHMERZPUNKT"
    COMPANY_WEBSITE             "https://schmerz.pk"
    BUNDLE_ID                   "com.schmerz.schmerzette"
    PLUGIN_NAME                 "SCHMERZETTE"
    PRODUCT_NAME                "SCHMERZETTE"
    PLUGIN_MANUFACTURER_CODE    Schm
    PLUGIN_CODE                 Szet
    FORMATS                     ${SCHMERZETTE_FORMATS}
    VERSION                     ${PROJECT_VERSION}
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
    VST3_CATEGORIES             Fx
    AU_MAIN_TYPE                kAudioUnitType_Effect
)

target_compile_definitions (SCHMERZETTE PUBLIC
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# The editor's fonts (SIL OFL 1.1, licences beside them) and images. Generated names look like BinaryData::faceplate_jpg and ..._jpgSize.
juce_add_binary_data (SchmerzBinaryData
    HEADER_NAME BinaryData.h
    SOURCES
        Resources/Fonts/Barlow-Medium.ttf
        Resources/Fonts/Barlow-SemiBold.ttf
        Resources/Fonts/SchibstedGrotesk-Regular.ttf
        Resources/Images/faceplate.jpg
        Resources/Images/cassette.jpg
        Resources/Images/dial.png
        Resources/Images/vu_face.png
        Resources/Images/reel_left.png
        Resources/Images/reel_right.png)

file (GLOB_RECURSE SCHMERZETTE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/Source/*.cpp")

target_sources (SCHMERZETTE PRIVATE ${SCHMERZETTE_SOURCES})
target_include_directories (SCHMERZETTE PRIVATE Source Source/engine)

target_link_libraries (SCHMERZETTE
    PRIVATE
        SchmerzBinaryData
        juce::juce_audio_plugin_client
        juce::juce_audio_processors
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# Optional JUCE tests: the editor (renders PNGs, drives controls), preset storage and a host smoke test that loads the built VST3. cmake -DSCHMERZETTE_JUCE_TESTS=ON
option (SCHMERZETTE_JUCE_TESTS "Build the JUCE tests in Tests/" OFF)
if (SCHMERZETTE_JUCE_TESTS)
    foreach (t EditorTest PresetStoreTest HostSmokeTest StateRoundTripTest)
        juce_add_console_app (Schmerz${t} PRODUCT_NAME "Schmerz${t}")
        target_sources (Schmerz${t} PRIVATE Tests/${t}.cpp)
        target_include_directories (Schmerz${t} PRIVATE Source Source/engine)
        target_compile_definitions (Schmerz${t} PRIVATE JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1 SCHMERZETTE_VERSION="${PROJECT_VERSION}")
        target_link_libraries (Schmerz${t} PRIVATE SCHMERZETTE SchmerzBinaryData juce::juce_audio_utils juce::juce_gui_extra juce::juce_dsp juce::juce_recommended_config_flags)
    endforeach()
endif()
