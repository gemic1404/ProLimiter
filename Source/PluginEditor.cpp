#include "PluginEditor.h"

ProLimiterAudioProcessorEditor::ProLimiterAudioProcessorEditor(ProLimiterAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&metal);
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
    subtitle.setText("MASTERING  |  PEAK LIMITER  |  AUTO GAIN", juce::dontSendNotification);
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
    setSize(1000, 650);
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
    auto* label = captions.add(new juce::Label());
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

ProLimiterAudioProcessorEditor::~ProLimiterAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void ProLimiterAudioProcessorEditor::MetalLook::drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&)
{
    const float r = juce::jmin(w, h) * 0.43f;
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    const float angle = start + pos * (end-start);
    juce::Path track, lit;
    track.addCentredArc(cx, cy, r, r, 0, start, end, true);
    lit.addCentredArc(cx, cy, r, r, 0, start, angle, true);
    g.setColour(juce::Colour(0xff343b43)); g.strokePath(track, juce::PathStrokeType(6));
    g.setColour(juce::Colour(0x5522bbff)); g.strokePath(lit, juce::PathStrokeType(12));
    g.setColour(juce::Colour(0xff39d8ff)); g.strokePath(lit, juce::PathStrokeType(4));
    const float d = r * 0.82f;
    g.setColour(juce::Colours::black); g.fillEllipse(cx-d-3,cy-d-3,2*d+6,2*d+6);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffb5b8bc),cx-d,cy-d,juce::Colour(0xff24272a),cx+d,cy+d,false));
    g.fillEllipse(cx-d,cy-d,2*d,2*d);
    for(int i=1;i<25;++i) { float rr=d*i/25.0f; g.setColour(juce::Colours::white.withAlpha(i%2 ? 0.055f : 0.025f)); g.drawEllipse(cx-rr,cy-rr,2*rr,2*rr,0.6f); }
    g.setColour(juce::Colour(0xff9cecff));
    g.drawLine(cx+std::sin(angle)*d*0.55f,cy-std::cos(angle)*d*0.55f,cx+std::sin(angle)*d*0.94f,cy-std::cos(angle)*d*0.94f,3);
}

void ProLimiterAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff141619));
    for(int y=0;y<getHeight();y+=3) { g.setColour(juce::Colours::white.withAlpha(0.025f)); g.drawHorizontalLine(y,0,(float)getWidth()); }
    g.setColour(juce::Colour(0xffffc84a)); g.drawHorizontalLine(110,15,985);
    auto meter = [&](int x, const juce::String& name, float level, bool reduction) {
        g.setColour(juce::Colour(0xff090b0e)); g.fillRoundedRectangle((float)x,125,94,385,8);
        g.setColour(juce::Colours::white); g.setFont(13); g.drawFittedText(name,x,135,94,30,juce::Justification::centred,2);
        for(int i=0;i<32;++i) { float t=(i+1)/32.0f; g.setColour(t<=level ? (reduction ? juce::Colour(0xff26caff) : t>0.85f ? juce::Colour(0xffffd343) : juce::Colour(0xff53dc48)) : juce::Colour(0xff20272b)); g.fillRect(x+25,470-i*9,44,7); }
    };
    auto peak=[](float v){return juce::jlimit(0.0f,1.0f,(juce::Decibels::gainToDecibels(v,-48.0f)+48)/48);};
    meter(15,"INPUT",peak(processor.inputPeak.load()),false);
    meter(785,"GAIN REDUCTION",processor.gainReduction.load()/18,true);
    meter(890,"OUTPUT",peak(processor.outputPeak.load()),false);
    g.setColour(juce::Colour(0xff090b0e)); g.fillRoundedRectangle(20,550,960,85,8);
    juce::Path trace; for(int i=0;i<120;++i){float x=30+i*940.0f/119; float y=625-juce::jlimit(0.0f,1.0f,history[(historyPos+i)%120])*60; if(i==0)trace.startNewSubPath(x,y);else trace.lineTo(x,y);}
    g.setColour(juce::Colour(0xff32caff));g.strokePath(trace,juce::PathStrokeType(1.5f));
}

void ProLimiterAudioProcessorEditor::resized()
{
    title.setBounds(200,5,600,48); byline.setBounds(200,52,600,27); subtitle.setBounds(200,80,600,25);
    autoGain.setBounds(125,125,150,30); autoMakeup.setBounds(290,125,150,30); stereoLink.setBounds(455,125,150,30); limiterOn.setBounds(620,125,150,30);
    juce::Slider* sliders[]={&input,&threshold,&ceiling,&attack,&release,&lookahead,&target};
    for(int i=0;i<7;++i){int x=i<3?125+i*215:125+(i-3)*160; int y=i<3?190:400; int w=i<3?200:150; int h=i<3?165:105; captions[i]->setBounds(x,y-25,w,24); sliders[i]->setBounds(x,y,w,h);}
    inputMeter.setBounds(10,510,190,35); outputMeter.setBounds(790,510,200,35); grMeter.setBounds(220,510,270,35); loudness.setBounds(500,510,280,35);
}

void ProLimiterAudioProcessorEditor::timerCallback()
{
    history[historyPos] = processor.outputPeak.load(); historyPos = (historyPos + 1) % 120; repaint();
    auto db = [](float x) { return x > 1.0e-8f ? 20.0f * std::log10(x) : -100.0f; };
    inputMeter.setText("INPUT  " + juce::String(db(processor.inputPeak.load()), 1) + " dBFS", juce::dontSendNotification);
    outputMeter.setText("OUTPUT  " + juce::String(db(processor.outputPeak.load()), 1) + " dBFS", juce::dontSendNotification);
    grMeter.setText("GAIN REDUCTION  " + juce::String(processor.gainReduction.load(), 1) + " dB", juce::dontSendNotification);
    loudness.setText("TARGET  " + juce::String(processor.parameters.getRawParameterValue("target")->load(), 1) + " LUFS*", juce::dontSendNotification);
}
