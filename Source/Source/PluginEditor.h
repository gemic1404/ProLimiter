#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ProLimiterAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       private juce::Timer
{
public:
    explicit ProLimiterAudioProcessorEditor(ProLimiterAudioProcessor&);
    ~ProLimiterAudioProcessorEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    struct MetalLook : juce::LookAndFeel_V4 {
        void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    } metal;
    juce::OwnedArray<juce::Label> captions;
    std::array<float, 120> history {};
    int historyPos = 0;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    ProLimiterAudioProcessor& processor;
    juce::Label title, byline, subtitle;
    juce::Slider input, threshold, ceiling, attack, release, lookahead, target;
    juce::ToggleButton autoGain, autoMakeup, stereoLink, limiterOn;
    juce::Label inputMeter, outputMeter, grMeter, loudness;
    std::vector<std::unique_ptr<SliderAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    void setupSlider(juce::Slider&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProLimiterAudioProcessorEditor)
};
