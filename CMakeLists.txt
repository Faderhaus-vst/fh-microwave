cmake_minimum_required(VERSION 3.22)

# --- muss vor project() stehen -------------------------------------------------
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal Binary")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")

project(Microwave VERSION 1.3.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_subdirectory(libs/JUCE)
include(design/DesignSystem.cmake)
add_subdirectory(libs/clap-juce-extensions EXCLUDE_FROM_ALL)

# --- Schriften und Texturen als BinaryData ------------------------------------
# Schriften alle unter SIL OFL (Lizenzen in assets/fonts), Texturen aus dem
# Design-Handoff vom 17.11.2026 (errechnet, frei verwendbar).
juce_add_binary_data(MicrowaveAssets SOURCES
    assets/fonts/BarlowCondensed-Medium.ttf
    assets/fonts/BarlowCondensed-SemiBold.ttf
    assets/fonts/BarlowCondensed-Bold.ttf
    assets/fonts/BarlowCondensed-ExtraBold.ttf
    assets/fonts/ShareTechMono-Regular.ttf
    assets/fonts/Orbitron-Variable.ttf
    assets/fonts/VT323-Regular.ttf
    assets/fonts/Pacifico-Regular.ttf
    assets/textures/brushed.png
    assets/textures/grain.png
    assets/textures/scratches.png
    assets/textures/smudge.png
    assets/textures/soot.png)

set_target_properties(MicrowaveAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

# --- Wohin die gebaute VST3 kopiert wird ---------------------------------------
# Muss vor juce_add_plugin stehen: JUCE liest JUCE_VST3_COPY_DIR dort einmalig
# mit get_target_property aus, spaetere Aenderungen wirken nicht mehr.
#
# JUCE zielt unter Windows auf "%CommonProgramW6432%/VST3", also
# "C:/Program Files/Common Files/VST3". Dieser Ordner ist ohne
# Administratorrechte nicht beschreibbar, und weil der Kopierschritt POST_BUILD
# haengt, faellt damit der ganze Build um - nicht nur die Installation.
# Voreingestellt ist deshalb der benutzereigene VST3-Ort, der ohne Elevation
# funktioniert. Wer doch in den Systemordner will, baut aus einer Eingabe-
# aufforderung mit Administratorrechten und setzt:
#   -DMICROWAVE_VST3_DIR="C:/Program Files/Common Files/VST3"
#
# Unter macOS bleibt alles wie gehabt: ~/Library/Audio/Plug-Ins/VST3.
if(WIN32)
    set(MICROWAVE_VST3_DIR "$ENV{LOCALAPPDATA}/Programs/Common/VST3"
        CACHE PATH "Zielordner, in den die VST3 nach dem Bauen kopiert wird")
    set_property(GLOBAL PROPERTY JUCE_VST3_COPY_DIR "${MICROWAVE_VST3_DIR}")
    message(STATUS "VST3 wird nach ${MICROWAVE_VST3_DIR} kopiert")
endif()

# --- Test-Build ----------------------------------------------------------------
# Wie bei den Kit-Plugins: eigener Name "(test)" und eigener Herstellercode,
# damit die DAW Test- und Release-Version getrennt fuehrt. Nie in einen
# Plugin-Ordner kopieren; gesammelt wird mit dem Kit-Skript collect-vsts.ps1.
#   cmake -S . -B build-test -A x64 -DPB_TEST_BUILD=ON
option(PB_TEST_BUILD "Test-Build: Name mit (test), eigene Plugin-ID" OFF)
set(MICROWAVE_PRODUCT "FH Microwave")
set(MICROWAVE_PLUGIN_NAME "FH Microwave")
set(MICROWAVE_MANUFACTURER Mipe)
set(MICROWAVE_BUNDLE "com.faderhaus.microwave")
# Nach dem Bauen in den VST3-Ordner kopieren (fuer Release-Builds und frische Klone: -DMICROWAVE_INSTALL_AFTER_BUILD=OFF)
option(MICROWAVE_INSTALL_AFTER_BUILD "VST3 nach dem Bauen nach MICROWAVE_VST3_DIR kopieren" ON)
set(MICROWAVE_COPY ${MICROWAVE_INSTALL_AFTER_BUILD})
if(PB_TEST_BUILD)
    set(MICROWAVE_PRODUCT "FH Microwave (test)")
    set(MICROWAVE_PLUGIN_NAME "FH Microwave (test)")
    set(MICROWAVE_MANUFACTURER Pbts)
    set(MICROWAVE_BUNDLE "com.faderhaus.microwave.test")
    set(MICROWAVE_COPY FALSE)
endif()

# --- Plugin --------------------------------------------------------------------
juce_add_plugin(Microwave
    PRODUCT_NAME              "${MICROWAVE_PRODUCT}"
    PLUGIN_NAME               "${MICROWAVE_PLUGIN_NAME}"
    COMPANY_NAME              "Faderhaus"
    BUNDLE_ID                 "${MICROWAVE_BUNDLE}"
    PLUGIN_MANUFACTURER_CODE  ${MICROWAVE_MANUFACTURER}
    PLUGIN_CODE               Micr
    IS_SYNTH                  FALSE
    NEEDS_MIDI_INPUT          FALSE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD   ${MICROWAVE_COPY}
    VST3_CATEGORIES           Fx Distortion
    AU_MAIN_TYPE              kAudioUnitType_Effect
    ICON_BIG                  "${CMAKE_CURRENT_SOURCE_DIR}/assets/logo.svg"
    FORMATS                   VST3 AU Standalone)

# Seit dem Redesign vom 17.11.2026 hat jedes Geraet eigene Radien und Symbole
# (SPEC §7) - die Tokens des Designsystems werden nicht mehr gebraucht.
# Das Snapshot-Werkzeug bleibt.
design_system_add_editor_snapshot(Microwave)
target_include_directories(MicrowaveEditorSnapshot PRIVATE "${DESIGN_SYSTEM_DIR}")

clap_juce_extensions_plugin(TARGET Microwave
    CLAP_ID       "${MICROWAVE_BUNDLE}"
    CLAP_FEATURES audio-effect distortion)

target_sources(Microwave PRIVATE
    source/gui/Paint.cpp
    source/gui/Fonts.cpp
    source/gui/Garraum.cpp
    source/gui/Devices.cpp
    source/gui/ModeSkin.cpp
    source/DistortionEngine.cpp
    source/Presets.cpp
    source/dsp/Biquad.cpp
    source/modes/ClipperMode.cpp
    source/modes/FastDistMode.cpp
    source/modes/TubeAmpMode.cpp
    source/modes/ThermalClipMode.cpp
    source/modes/BlackoutMode.cpp
    source/modes/WavefoldMode.cpp
    source/PluginProcessor.cpp
    source/PluginEditor.cpp
    source/PbI18n.cpp
    source/Strings.cpp)

target_include_directories(Microwave PRIVATE source)

# Woerterbuch und Sprachbaustein (Kopie aus dem Kit) enthalten UTF-8-Text (Umlaute, Anfuehrungszeichen)
if(MSVC)
    set_source_files_properties(source/PbI18n.cpp source/Strings.cpp PROPERTIES COMPILE_OPTIONS /utf-8)
endif()

target_compile_definitions(Microwave PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0)

target_link_libraries(Microwave
    PRIVATE MicrowaveAssets juce::juce_audio_utils juce::juce_dsp juce::juce_opengl
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags)

# --- Tests (nur Host-Architektur, laeuft schneller) -----------------------------
juce_add_console_app(MicrowaveTests PRODUCT_NAME "MicrowaveTests")

target_sources(MicrowaveTests PRIVATE
    tests/DspTests.cpp
    source/DistortionEngine.cpp
    source/Presets.cpp
    source/dsp/Biquad.cpp
    source/modes/ClipperMode.cpp
    source/modes/FastDistMode.cpp
    source/modes/TubeAmpMode.cpp
    source/modes/ThermalClipMode.cpp
    source/modes/BlackoutMode.cpp
    source/modes/WavefoldMode.cpp)

target_include_directories(MicrowaveTests PRIVATE source tests)
target_compile_definitions(MicrowaveTests PRIVATE
    MICROWAVE_REFERENCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/reference")

target_compile_definitions(MicrowaveTests PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_STANDALONE_APPLICATION=1)

target_link_libraries(MicrowaveTests
    PRIVATE juce::juce_dsp
    PUBLIC  juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

set_target_properties(MicrowaveTests PROPERTIES OSX_ARCHITECTURES "${CMAKE_HOST_SYSTEM_PROCESSOR}")

# --- Vergleich gegen die FL-Vorlagen (SPEC Â§6) ---------------------------------
juce_add_console_app(MicrowaveCompare PRODUCT_NAME "MicrowaveCompare")

target_sources(MicrowaveCompare PRIVATE
    tests/CompareHarness.cpp
    source/DistortionEngine.cpp
    source/Presets.cpp
    source/dsp/Biquad.cpp
    source/modes/ClipperMode.cpp
    source/modes/FastDistMode.cpp
    source/modes/TubeAmpMode.cpp
    source/modes/ThermalClipMode.cpp
    source/modes/BlackoutMode.cpp
    source/modes/WavefoldMode.cpp)

target_include_directories(MicrowaveCompare PRIVATE source tests)

target_compile_definitions(MicrowaveCompare PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1)
target_compile_definitions(MicrowaveCompare PRIVATE
    MICROWAVE_REFERENCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/tests/reference")

target_link_libraries(MicrowaveCompare
    PRIVATE juce::juce_dsp juce::juce_audio_formats
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

set_target_properties(MicrowaveCompare PROPERTIES OSX_ARCHITECTURES "${CMAKE_HOST_SYSTEM_PROCESSOR}")

# --- Screenshots des Editors (Redesign 17.11.2026) ----------------------------
juce_add_console_app(MicrowaveShots PRODUCT_NAME "MicrowaveShots")

target_sources(MicrowaveShots PRIVATE
    tests/Screenshots.cpp
    source/gui/Paint.cpp
    source/gui/Fonts.cpp
    source/gui/Garraum.cpp
    source/gui/Devices.cpp
    source/gui/ModeSkin.cpp
    source/DistortionEngine.cpp
    source/Presets.cpp
    source/dsp/Biquad.cpp
    source/modes/ClipperMode.cpp
    source/modes/FastDistMode.cpp
    source/modes/TubeAmpMode.cpp
    source/modes/ThermalClipMode.cpp
    source/modes/BlackoutMode.cpp
    source/modes/WavefoldMode.cpp
    source/PluginProcessor.cpp
    source/PluginEditor.cpp
    source/PbI18n.cpp
    source/Strings.cpp)

target_include_directories(MicrowaveShots PRIVATE source tests)

target_compile_definitions(MicrowaveShots PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_STANDALONE_APPLICATION=1
    JucePlugin_Name="Microwave" JucePlugin_IsSynth=0 JucePlugin_IsMidiEffect=0
    JucePlugin_WantsMidiInput=0 JucePlugin_ProducesMidiOutput=0)

target_link_libraries(MicrowaveShots
    PRIVATE MicrowaveAssets juce::juce_audio_utils juce::juce_dsp juce::juce_opengl
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

set_target_properties(MicrowaveShots PROPERTIES OSX_ARCHITECTURES "${CMAKE_HOST_SYSTEM_PROCESSOR}")

# --- Pruefung "keine fehlende Uebersetzung" (wie pb_add_i18n_test im Kit, I18N.md) ---
# Woerterbuch vollstaendig (Englisch + Deutsch), kein deutscher Text und kein unbekannter Schluessel in source/.
juce_add_console_app(MicrowaveI18nTest PRODUCT_NAME "MicrowaveI18nTest")
target_sources(MicrowaveI18nTest PRIVATE source/Strings.cpp source/PbI18n.cpp tests/PbI18nTest.cpp)
target_include_directories(MicrowaveI18nTest PRIVATE source)
target_compile_definitions(MicrowaveI18nTest PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0
    PB_I18N_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/source"
    PB_I18N_STRINGS_FILES="${CMAKE_CURRENT_SOURCE_DIR}/source/Strings.cpp|${CMAKE_CURRENT_SOURCE_DIR}/source/PbI18n.cpp")
if(MSVC)
    target_compile_options(MicrowaveI18nTest PRIVATE /utf-8)
endif()
target_link_libraries(MicrowaveI18nTest
    PRIVATE juce::juce_gui_basics
    PUBLIC  juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
set_target_properties(MicrowaveI18nTest PROPERTIES OSX_ARCHITECTURES "${CMAKE_HOST_SYSTEM_PROCESSOR}")

enable_testing()
add_test(NAME dsp COMMAND MicrowaveTests)
add_test(NAME i18n COMMAND MicrowaveI18nTest)
