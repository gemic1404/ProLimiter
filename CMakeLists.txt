cmake_minimum_required(VERSION 3.22)
project(ProLimiter VERSION 1.0.0)

# Place JUCE in a folder named JUCE beside this CMakeLists.txt,
# or change this path to your JUCE checkout.
add_subdirectory(JUCE)

juce_add_plugin(ProLimiter
    COMPANY_NAME "Nenad Siskov"
    PLUGIN_MANUFACTURER_CODE Nnsk
    PLUGIN_CODE PrLm
    FORMATS VST3 Standalone
    PRODUCT_NAME "Pro Limiter"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

juce_generate_juce_header(ProLimiter)

target_sources(ProLimiter PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_compile_features(ProLimiter PRIVATE cxx_std_17)
target_compile_definitions(ProLimiter PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(ProLimiter PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)
