#pragma once
#include <JuceHeader.h>

class ProLimiterAudioProcessor : public juce::AudioProcessor
{
public:
    ProLimiterAudioProcessor();
    ~ProLimiterAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Pro Limiter"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 1.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    std::atomic<float> inputPeak { 0.0f }, outputPeak { 0.0f }, gainReduction { 0.0f };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::AudioBuffer<float> delayBuffer;
    int delayWritePosition = 0;
    int lookaheadSamples = 0;
    double currentSampleRate = 44100.0;
    float envelope[2] { 1.0f, 1.0f };
    float autoGainSmoothed = 1.0f;
    float rmsEnvelope = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ProLimiterAudioProcessor)
};
