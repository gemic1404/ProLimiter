#include "PluginProcessor.h"
#include "PluginEditor.h"

static inline float dbToGain(float db) { return std::pow(10.0f, db / 20.0f); }
static inline float gainToDb(float g) { return 20.0f * std::log10(std::max(g, 1.0e-9f)); }

ProLimiterAudioProcessor::ProLimiterAudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ProLimiterAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    auto addFloat = [&p](const char* id, const char* name, NormalisableRange<float> range, float def)
    { p.push_back(std::make_unique<AudioParameterFloat>(id, name, range, def)); };
    addFloat("input", "Input Gain", {-24.0f, 24.0f, 0.01f}, 0.0f);
    addFloat("threshold", "Threshold", {-24.0f, 0.0f, 0.01f}, -0.5f);
    addFloat("ceiling", "Ceiling", {-6.0f, 0.0f, 0.01f}, -0.2f);
    addFloat("attack", "Attack", {0.1f, 20.0f, 0.01f}, 1.0f);
    addFloat("release", "Release", {10.0f, 1000.0f, 0.1f}, 100.0f);
    addFloat("lookahead", "Lookahead", {0.0f, 10.0f, 0.01f}, 2.0f);
    addFloat("target", "Target LUFS", {-24.0f, -8.0f, 0.1f}, -14.0f);
    p.push_back(std::make_unique<AudioParameterBool>("autogain", "Auto Gain", false));
    p.push_back(std::make_unique<AudioParameterBool>("makeup", "Auto Makeup", true));
    p.push_back(std::make_unique<AudioParameterBool>("stereolink", "Stereo Link", true));
    p.push_back(std::make_unique<AudioParameterBool>("limiter", "Limiter Active", true));
    return {p.begin(), p.end()};
}

void ProLimiterAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const int maxDelay = juce::jmax(1, (int) std::ceil(sampleRate * 0.012));
    delayBuffer.setSize(getTotalNumOutputChannels(), maxDelay + samplesPerBlock + 1);
    delayBuffer.clear();
    delayWritePosition = 0;
    lookaheadSamples = 0;
    envelope[0] = envelope[1] = 1.0f;
    autoGainSmoothed = 1.0f;
    rmsEnvelope = 0.0f;
}

void ProLimiterAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(buffer.getNumChannels(), delayBuffer.getNumChannels());
    const int samples = buffer.getNumSamples();

    const float inputDb = parameters.getRawParameterValue("input")->load();
    const float thresholdDb = parameters.getRawParameterValue("threshold")->load();
    const float ceilingDb = parameters.getRawParameterValue("ceiling")->load();
    const float attackMs = parameters.getRawParameterValue("attack")->load();
    const float releaseMs = parameters.getRawParameterValue("release")->load();
    const float lookaheadMs = parameters.getRawParameterValue("lookahead")->load();
    const float targetLufs = parameters.getRawParameterValue("target")->load();
    const bool autoGain = parameters.getRawParameterValue("autogain")->load() > 0.5f;
    const bool autoMakeup = parameters.getRawParameterValue("makeup")->load() > 0.5f;
    const bool stereoLink = parameters.getRawParameterValue("stereolink")->load() > 0.5f;
    const bool active = parameters.getRawParameterValue("limiter")->load() > 0.5f;

    if (channels < 1 || channels > 2 || delayBuffer.getNumSamples() == 0) return;
    const float inputGain = dbToGain(inputDb);
    const float ceiling = dbToGain(ceilingDb);
    const float threshold = dbToGain(thresholdDb);
    lookaheadSamples = juce::jlimit(0, delayBuffer.getNumSamples() - 1,
        (int) std::round(currentSampleRate * lookaheadMs * 0.001));
    const float attackCoeff = std::exp(-1.0f / (float)(currentSampleRate * attackMs * 0.001));
    const float releaseCoeff = std::exp(-1.0f / (float)(currentSampleRate * releaseMs * 0.001));
    const float rmsCoeff = std::exp(-1.0f / (float)(currentSampleRate * 0.4));
    const float autoCoeff = 1.0f - std::exp(-1.0f / (float)(currentSampleRate * 0.5));
    float peakIn = 0.0f, peakOut = 0.0f, maxGR = 0.0f;
    for (int n = 0; n < samples; ++n)
    {
        float dry[2] {}, detector[2] {};
        float sumSquares = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
        {
            dry[ch] = buffer.getSample(ch, n);
            const float x = dry[ch] * inputGain;
            sumSquares += x * x;
            peakIn = juce::jmax(peakIn, std::abs(dry[ch]));
        }
        rmsEnvelope = rmsCoeff * rmsEnvelope + (1.0f - rmsCoeff) * sumSquares / channels;
        const float rmsDb = gainToDb(std::sqrt(rmsEnvelope));
        const float desiredAuto = active && autoGain && rmsDb > -60.0f
            ? dbToGain(juce::jlimit(-12.0f, 12.0f, targetLufs - rmsDb)) : 1.0f;
        autoGainSmoothed += autoCoeff * (desiredAuto - autoGainSmoothed);
        const float makeup = autoMakeup ? juce::jmin(4.0f, 1.0f / threshold) : 1.0f;
        for (int ch = 0; ch < channels; ++ch)
        {
            const float x = dry[ch] * inputGain * autoGainSmoothed;
            detector[ch] = std::abs(x);
            delayBuffer.setSample(ch, delayWritePosition, x);
        }
        if (stereoLink && channels == 2)
        {
            detector[0] = detector[1] = juce::jmax(detector[0], detector[1]);
            envelope[0] = envelope[1] = juce::jmin(envelope[0], envelope[1]);
        }
        const int readPosition = (delayWritePosition - lookaheadSamples + delayBuffer.getNumSamples()) % delayBuffer.getNumSamples();
        for (int ch = 0; ch < channels; ++ch)
        {
            const float target = active ? juce::jmin(1.0f, threshold / juce::jmax(detector[ch], 1.0e-9f)) : 1.0f;
            const float coeff = target < envelope[ch] ? attackCoeff : releaseCoeff;
            envelope[ch] = active ? coeff * envelope[ch] + (1.0f - coeff) * target : 1.0f;
            const float delayed = delayBuffer.getSample(ch, readPosition);
            const float preLimit = delayed * makeup;
            const float y = active ? juce::jlimit(-ceiling, ceiling, preLimit * envelope[ch]) : dry[ch];
            if (active) maxGR = juce::jmax(maxGR, -gainToDb(envelope[ch]));
            buffer.setSample(ch, n, y);
            peakOut = juce::jmax(peakOut, std::abs(y));
        }
        delayWritePosition = (delayWritePosition + 1) % delayBuffer.getNumSamples();
    }

    inputPeak.store(peakIn);
    outputPeak.store(peakOut);
    gainReduction.store(maxGR);
}

juce::AudioProcessorEditor* ProLimiterAudioProcessor::createEditor()
{
    return new ProLimiterAudioProcessorEditor(*this);
}

void ProLimiterAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void ProLimiterAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ProLimiterAudioProcessor();
}
