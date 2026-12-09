#include "PluginEditor.h"

ProLimiterAudioProcessorEditor::ProLimiterAudioProcessorEditor(ProLimiterAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 590);
    title.setText("PRO LIMITER", juce::dontSendNotification);
    title.setJustificationType(juce::Justification::centred);
    title.setFont(juce::Font(juce::FontOptions(34.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xffffc84a));
    addAndMakeVisible(title);
    byline.setText("BY NENAD SISKOV", juce::dontSendNotification);
    byline.setJustificationType(juce::Justification::centred);
    byline.setFont(juce::Font(juce::FontOptions(17.0f, juce::Font::bold)));
    byline.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(byline);
    subtitle.setText("MASTERING  •  TRUE PEAK  •  AUTO GAIN", juce::dontSendNotification);
    subtitle.setJustificationType(juce::Justification::centred);
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xffffd34e));
    addAndMakeVisible(subtitle);

    setupSlider(input, "Input Gain");
    setupSlider(threshold, "Threshold");
    setupSlider(ceiling, "Ceiling");
    setupSlider(attack, "Attack");
    setupSlider(release, "Release");
    setupSlider(lookahead, "Lookahead");
    setupSlider(target, "Target LUFS");

    auto addToggle = [this](juce::ToggleButton& b, const juce::String& text, const char* id)
    {
        b.setButtonText(text);
        b.setColour(juce::ToggleButton::textColourId, juce::Colours::white);
        addAndMakeVisible(b);
        buttonAttachments.push_back(std::make_unique<ButtonAttachment>(processor.parameters, id, b));
    };
    addToggle(autoGain, "AUTO GAIN", "autogain");
    addToggle(autoMakeup, "AUTO MAKEUP", "makeup");
    addToggle(stereoLink, "STEREO LINK", "stereolink");
    addToggle(limiterOn, "LIMITER ON", "limiter");

    for (auto* l : { &inputMeter, &outputMeter, &grMeter, &loudness })
    {
        l->setJustificationType(juce::Justification::centred);
        l->setColour(juce::Label::textColourId, juce::Colour(0xff55d9ff));
        l->setFont(juce::Font(juce::FontOptions(15.0f, juce::Font::bold)));
        addAndMakeVisible(*l);
    }
    startTimerHz(15);
}

void ProLimiterAudioProcessorEditor::setupSlider(juce::Slider& s, const juce::String& name)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 90, 22);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff16bfff));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffffce4d));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff555555));
    addAndMakeVisible(s);
    auto* label = new juce::Label();
    label->setText(name, juce::dontSendNotification);
    label->setJustificationType(juce::Justification::centred);
    label->setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(*label);
    s.getProperties().set("caption", name);
    sliderAttachments.push_back(std::make_unique<SliderAttachment>(processor.parameters,
        name == "Input Gain" ? "input" : name == "Threshold" ? "threshold" :
        name == "Ceiling" ? "ceiling" : name == "Attack" ? "attack" :
        name == "Release" ? "release" : name == "Lookahead" ? "lookahead" : "target", s));
}

void ProLimiterAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff17191d));
    g.setColour(juce::Colour(0xff35383e));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8), 12.0f, 1.5f);
    g.setColour(juce::Colour(0xffffc84a));
    g.drawLine(18.0f, 112.0f, (float)getWidth() - 18.0f, 112.0f, 2.0f);
    g.setColour(juce::Colour(0xff292d33));
    g.fillRoundedRectangle(20.0f, 430.0f, (float)getWidth() - 40.0f, 135.0f, 8.0f);
    g.setColour(juce::Colour(0xff55d9ff));
    g.drawRoundedRectangle(20.0f, 430.0f, (float)getWidth() - 40.0f, 135.0f, 8.0f, 1.0f);
}

void ProLimiterAudioProcessorEditor::resized()
{
    title.setBounds(200, 12, 500, 48);
    byline.setBounds(250, 56, 400, 28);
    subtitle.setBounds(180, 86, 540, 25);

    input.setBounds(45, 165, 160, 190);
    threshold.setBounds(250, 165, 160, 190);
    ceiling.setBounds(455, 165, 160, 190);
    target.setBounds(660, 165, 180, 190);

    autoGain.setBounds(45, 125, 160, 30);
    autoMakeup.setBounds(250, 125, 160, 30);
    stereoLink.setBounds(455, 125, 160, 30);
    limiterOn.setBounds(660, 125, 160, 30);

    attack.setBounds(90, 355, 150, 100);
    release.setBounds(285, 355, 150, 100);
    lookahead.setBounds(480, 355, 150, 100);

    inputMeter.setBounds(35, 475, 190, 45);
    outputMeter.setBounds(245, 475, 190, 45);
    grMeter.setBounds(455, 475, 190, 45);
    loudness.setBounds(665, 475, 190, 45);
}

void ProLimiterAudioProcessorEditor::timerCallback()
{
    auto db = [](float x) { return x > 1.0e-8f ? 20.0f * std::log10(x) : -100.0f; };
    inputMeter.setText("INPUT  " + juce::String(db(processor.inputPeak.load()), 1) + " dBFS", juce::dontSendNotification);
    outputMeter.setText("OUTPUT  " + juce::String(db(processor.outputPeak.load()), 1) + " dBFS", juce::dontSendNotification);
    grMeter.setText("GAIN REDUCTION  " + juce::String(processor.gainReduction.load(), 1) + " dB", juce::dontSendNotification);
    loudness.setText("TARGET  " + juce::String(processor.parameters.getRawParameterValue("target")->load(), 1) + " LUFS*", juce::dontSendNotification);
}
