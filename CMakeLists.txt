cmake_minimum_required(VERSION 3.22)

project(MonolithRider VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_subdirectory(third_party/JUCE)

# Shared OBELISK DSP embedded Google Fonts (SIL OFL)
juce_add_binary_data(ObeliskFonts
    NAMESPACE ObeliskFonts
    SOURCES
        libs/obelisk_ui/assets/fonts/Urbanist-Bold.ttf
        libs/obelisk_ui/assets/fonts/Urbanist-SemiBold.ttf
        libs/obelisk_ui/assets/fonts/Montserrat-SemiBold.ttf
        libs/obelisk_ui/assets/fonts/Poppins-Medium.ttf
        libs/obelisk_ui/assets/fonts/Poppins-SemiBold.ttf
        libs/obelisk_ui/assets/insound_logo.svg
)

# Platform-aware plugin formats (VST3 on Windows; no Standalone)
if(APPLE)
    set(MONOLITH_FORMATS AU VST3)
elseif(UNIX)
    set(MONOLITH_FORMATS VST3 LV2)
else()
    set(MONOLITH_FORMATS VST3)
endif()

# Headless DSP + State + AudioProcessor static core library (shared by plugin & integration tests)
add_library(MonolithRiderCore STATIC
    src/dsp/RiderEngine.cpp
    src/state/Localization.cpp
    src/state/PluginState.cpp
    src/PluginProcessor.cpp
)

target_include_directories(MonolithRiderCore PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/libs"
)

target_compile_definitions(MonolithRiderCore PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    NOMINMAX
)

target_compile_options(MonolithRiderCore PUBLIC
    $<$<CXX_COMPILER_ID:MSVC>:/utf-8>
)

target_link_libraries(MonolithRiderCore PUBLIC
    juce::juce_audio_processors
    juce::juce_dsp
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)

# Main Audio Plugin target (VST3 / AU / LV2 / Standalone)
juce_add_plugin(MonolithRider
    VERSION ${PROJECT_VERSION}
    COMPANY_NAME "InSound audio"
    COMPANY_WEBSITE "https://insoundaudio.com"
    BUNDLE_ID "com.insoundaudio.monolithrider"
    PLUGIN_MANUFACTURER_CODE Obel
    PLUGIN_CODE Mrid
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    FORMATS ${MONOLITH_FORMATS}
    PRODUCT_NAME "MONOLITH RIDER"
    LV2URI "https://obeliskdsp.org/plugins/monolith-rider"
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
)

target_sources(MonolithRider PRIVATE
    libs/obelisk_ui/ObeliskLookAndFeel.cpp
    libs/obelisk_ui/AnalogVuMeter.cpp
    libs/obelisk_ui/ConsoleFader.cpp
    src/ui/OscilloscopeDisplay.cpp
    src/ui/AdvancedDrawer.cpp
    src/PluginEditor.cpp
    src/ui/PluginEditorFactory.cpp
)

target_link_libraries(MonolithRider
    PRIVATE
        MonolithRiderCore
        ObeliskFonts
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

# Automated end-to-end integration tests
enable_testing()

juce_add_console_app(MonolithRiderTests
    PRODUCT_NAME "MonolithRiderTests"
)

target_sources(MonolithRiderTests PRIVATE
    tests/MonolithRiderTests.cpp
)

target_link_libraries(MonolithRiderTests
    PRIVATE
        MonolithRiderCore
        juce::juce_audio_processors
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

add_test(NAME MonolithRiderIntegrationTests COMMAND MonolithRiderTests)

juce_add_console_app(MonolithRiderUiSmokeTest
    PRODUCT_NAME "MonolithRiderUiSmokeTest"
)

target_sources(MonolithRiderUiSmokeTest PRIVATE
    libs/obelisk_ui/ObeliskLookAndFeel.cpp
    libs/obelisk_ui/AnalogVuMeter.cpp
    libs/obelisk_ui/ConsoleFader.cpp
    src/ui/OscilloscopeDisplay.cpp
    src/ui/AdvancedDrawer.cpp
    src/PluginEditor.cpp
    src/ui/PluginEditorFactory.cpp
    tests/MonolithRiderEditorSmokeTest.cpp
)

target_link_libraries(MonolithRiderUiSmokeTest
    PRIVATE
        MonolithRiderCore
        ObeliskFonts
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

add_test(NAME MonolithRiderUiSmokeTest COMMAND MonolithRiderUiSmokeTest)
