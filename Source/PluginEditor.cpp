#include "PluginEditor.h"

void StudioRoomLookAndFeel::drawRotarySlider (juce::Graphics& g,
                                              int x, int y, int width, int height,
                                              float sliderPosProportional,
                                              float rotaryStartAngle,
                                              float rotaryEndAngle,
                                              juce::Slider& slider)
{
    const bool isDimmed = ! slider.isEnabled();
    const float alpha = isDimmed ? 0.36f : 1.0f;
    const int detents = static_cast<int> (slider.getProperties().getWithDefault ("numDetents", 0));
    const auto capHex = slider.getProperties().getWithDefault ("capColour", juce::String ("ff4a505c")).toString();
    const juce::Colour capCol = juce::Colour::fromString (capHex);

    const float boundsSize = static_cast<float> (std::min (width, height));
    const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const float radius = boundsSize * 0.34f;
    const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

    if (detents > 1)
    {
        // Classic Pultec Bakelite Detented Selector Knob
        const float dotRing = radius + 7.5f;
        for (int i = 0; i < detents; ++i)
        {
            const float frac = static_cast<float> (i) / static_cast<float> (detents - 1);
            const float a = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
            const float dx = cx + std::cos (a) * dotRing;
            const float dy = cy + std::sin (a) * dotRing;
            const bool active = (std::abs (frac - sliderPosProportional) < (0.45f / static_cast<float> (detents)));
            g.setColour ((active ? juce::Colour (0xffffc24d) : juce::Colour (0xff7e8694)).withAlpha (alpha));
            g.fillEllipse (dx - (active ? 2.8f : 1.6f), dy - (active ? 2.8f : 1.6f),
                           active ? 5.6f : 3.2f, active ? 5.6f : 3.2f);
        }

        g.setColour (juce::Colours::black.withAlpha (0.50f * alpha));
        g.fillEllipse (cx - radius + 2.0f, cy - radius + 3.0f, radius * 2.0f, radius * 2.0f);

        juce::ColourGradient bakelite (juce::Colour (0xff2b2e34).withAlpha (alpha), cx - radius * 0.5f, cy - radius * 0.6f,
                                       juce::Colour (0xff0c0e11).withAlpha (alpha), cx + radius * 0.5f, cy + radius * 0.7f, false);
        g.setGradientFill (bakelite);
        g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        g.setColour (juce::Colour (0xff565c66).withAlpha (alpha));
        g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.1f);

        // Brushed aluminum center insert
        const float capR = radius * 0.56f;
        juce::ColourGradient alu (juce::Colour (0xffdfe4ec).withAlpha (alpha), cx - capR * 0.4f, cy - capR * 0.5f,
                                  juce::Colour (0xff8a919e).withAlpha (alpha), cx + capR * 0.5f, cy + capR * 0.6f, false);
        g.setGradientFill (alu);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        // White/Cream Pultec Pointer Line
        const float ptrAngle = angle - juce::MathConstants<float>::halfPi;
        g.setColour (juce::Colour (0xfffaf6eb).withAlpha (alpha));
        g.drawLine (cx + std::cos (ptrAngle) * (capR * 0.35f), cy + std::sin (ptrAngle) * (capR * 0.35f),
                    cx + std::cos (ptrAngle) * (radius * 0.96f), cy + std::sin (ptrAngle) * (radius * 0.96f), 2.8f);
        return;
    }

    // Studio Console Knob
    const int numTicks = 10;
    const float tickInner = radius + 4.0f;
    const float tickOuter = radius + 7.5f;
    for (int i = 0; i <= numTicks; ++i)
    {
        const float frac = static_cast<float> (i) / static_cast<float> (numTicks);
        const float a = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle) - juce::MathConstants<float>::halfPi;
        const bool major = (i == 0 || i == numTicks || i == numTicks / 2);
        g.setColour ((major ? juce::Colour (0xffd8dde5) : juce::Colour (0xff676e7a)).withAlpha (alpha));
        g.drawLine (cx + std::cos (a) * tickInner,
                    cy + std::sin (a) * tickInner,
                    cx + std::cos (a) * (major ? tickOuter + 1.5f : tickOuter),
                    cy + std::sin (a) * (major ? tickOuter + 1.5f : tickOuter),
                    major ? 1.5f : 0.95f);
    }

    g.setColour (juce::Colours::black.withAlpha (0.48f * alpha));
    g.fillEllipse (cx - radius + 1.8f, cy - radius + 2.8f, radius * 2.0f, radius * 2.0f);

    juce::ColourGradient skirtGrad (juce::Colour (0xff3c4048).withAlpha (alpha), cx - radius * 0.4f, cy - radius * 0.6f,
                                    juce::Colour (0xff121418).withAlpha (alpha), cx + radius * 0.5f, cy + radius * 0.7f, false);
    g.setGradientFill (skirtGrad);
    g.fillEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colour (0xff5b616c).withAlpha (alpha));
    g.drawEllipse (cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    const float capR = radius * 0.65f;
    juce::ColourGradient capGrad (capCol.brighter (0.35f).withAlpha (alpha), cx - capR * 0.45f, cy - capR * 0.55f,
                                  capCol.darker (0.40f).withAlpha (alpha), cx + capR * 0.55f, cy + capR * 0.65f, false);
    g.setGradientFill (capGrad);
    g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
    g.setColour (capCol.darker (0.65f).withAlpha (alpha));
    g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 0.9f);

    const float ptrAngle = angle - juce::MathConstants<float>::halfPi;
    const float cosA = std::cos (ptrAngle);
    const float sinA = std::sin (ptrAngle);
    g.setColour (juce::Colour (0xfff9f6ec).withAlpha (alpha));
    g.drawLine (cx + cosA * (capR * 0.14f), cy + sinA * (capR * 0.14f),
                cx + cosA * (radius * 0.94f), cy + sinA * (radius * 0.94f), 2.3f);
}

void StudioRoomLookAndFeel::drawLinearSlider (juce::Graphics& g,
                                              int x, int y, int width, int height,
                                              float sliderPos,
                                              float minSliderPos,
                                              float maxSliderPos,
                                              const juce::Slider::SliderStyle style,
                                              juce::Slider& slider)
{
    juce::ignoreUnused (minSliderPos, maxSliderPos, style);

    const bool isDimmed = ! slider.isEnabled();
    const float alpha = isDimmed ? 0.35f : 1.0f;

    const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const float trackTop = static_cast<float> (y) - 3.0f;
    const float trackBottom = static_cast<float> (y + height) + 3.0f;

    g.setColour (juce::Colour (0xff0b0c0e).withAlpha (alpha));
    g.fillRoundedRectangle (cx - 3.0f, trackTop, 6.0f, trackBottom - trackTop, 2.5f);
    g.setColour (juce::Colour (0xff2e3238).withAlpha (alpha));
    g.drawRoundedRectangle (cx - 3.0f, trackTop, 6.0f, trackBottom - trackTop, 2.5f, 1.0f);

    const float midY = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    g.setColour (juce::Colour (0xffffb84d).withAlpha (alpha));
    g.drawLine (cx - 14.0f, midY, cx - 5.0f, midY, 1.4f);
    g.drawLine (cx + 5.0f,  midY, cx + 14.0f, midY, 1.4f);

    const float capW = 24.0f;
    const float capH = 16.0f;
    const float capX = cx - capW * 0.5f;
    const float capY = sliderPos - capH * 0.5f;

    g.setColour (juce::Colours::black.withAlpha (0.55f * alpha));
    g.fillRoundedRectangle (capX + 1.5f, capY + 2.5f, capW, capH, 2.5f);

    juce::ColourGradient capGrad (juce::Colour (0xff3c4046).withAlpha (alpha), capX, capY,
                                  juce::Colour (0xff17191c).withAlpha (alpha), capX, capY + capH, false);
    g.setGradientFill (capGrad);
    g.fillRoundedRectangle (capX, capY, capW, capH, 2.5f);

    g.setColour (juce::Colour (0xff5a6069).withAlpha (alpha));
    g.drawRoundedRectangle (capX, capY, capW, capH, 2.5f, 1.0f);

    g.setColour (juce::Colour (0xffffb84d).withAlpha (alpha));
    g.fillRect (capX + 2.0f, sliderPos - 1.1f, capW - 4.0f, 2.2f);
}

BarloStudioRoomAudioProcessorEditor::BarloStudioRoomAudioProcessorEditor (BarloStudioRoomAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lnf);
    setSize (920, 466);

    auto& apvts = audioProcessor.getAPVTS();

    const juce::Colour amberCap  (0xffb5741c);
    const juce::Colour blueCap   (0xff1e5684);
    const juce::Colour redCap    (0xff9c2424);
    const juce::Colour greenCap  (0xff266e46);
    const juce::Colour silverCap (0xff626974);
    const juce::Colour darkCap   (0xff2b2e34);

    // Bay 1: Studio Room Knobs
    configureKnob (sizeKnob,     100.0, " %",  amberCap);
    configureKnob (decayKnob,    0.78,  " s",  amberCap);
    configureKnob (preDelayKnob, 22.0,  " ms", blueCap);
    configureKnob (dampingKnob,  48.0,  " %",  greenCap);
    configureKnob (erTailKnob,   48.0,  " %",  silverCap);
    configureKnob (squashKnob,   0.0,   " %",  redCap);

    // Bay 2: Pultec HLF-3C Detented Knobs (11 exact vintage steps each!)
    configureKnob (lowCutKnob,   6.0,   "",    darkCap, 11);
    configureKnob (highCutKnob,  7.0,   "",    darkCap, 11);

    // Bay 3: 666 Hz Split Shelf Faders + Width / Mix / Out Knobs
    configureShelfFader (shelfLowSlider);
    configureShelfFader (shelfHighSlider);
    configureKnob (widthKnob,    100.0, " %",  blueCap);
    configureKnob (mixKnob,      20.0,  " %",  amberCap);
    configureKnob (outKnob,      0.0,   " dB", silverCap);

    for (auto* s : { &sizeKnob, &decayKnob, &preDelayKnob, &dampingKnob, &erTailKnob, &squashKnob,
                     &lowCutKnob, &highCutKnob, &shelfLowSlider, &shelfHighSlider,
                     &widthKnob, &mixKnob, &outKnob })
        addAndMakeVisible (*s);

    sizeAttach      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "roomSize",     sizeKnob);
    decayAttach     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "decaySec",     decayKnob);
    preDelayAttach  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "preDelayMs",   preDelayKnob);
    dampingAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "dampingPct",   dampingKnob);
    erTailAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "erTailPct",    erTailKnob);
    squashAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "squashPct",    squashKnob);
    lowCutAttach    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "hlfLowCut",    lowCutKnob);
    highCutAttach   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "hlfHighCut",   highCutKnob);
    shelfLowAttach  = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "shelfLow666",  shelfLowSlider);
    shelfHighAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "shelfHigh666", shelfHighSlider);
    widthAttach     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "widthPct",     widthKnob);
    mixAttach       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "mixPct",       mixKnob);
    outAttach       = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, "outDb",        outKnob);

    const juce::Colour amberOn   (0xffb57414);
    const juce::Colour greenOn   (0xff237a45);
    const juce::Colour blueOn    (0xff1b5e91);
    const juce::Colour redOn     (0xffa62626);
    const juce::Colour neutralOn (0xff4f5561);

    stylePillButton (killDryBtn,   blueOn);
    stylePillButton (activeBtn,    redOn);
    stylePillButton (boothBtn,     blueOn);
    stylePillButton (woodBtn,      amberOn);
    stylePillButton (chamberBtn,   greenOn);
    stylePillButton (hlfInBtn,     greenOn);
    stylePillButton (shelfInBtn,   greenOn);
    stylePillButton (shelfFlatBtn, neutralOn);

    auto setChoice = [this] (const char* id, int idx)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (static_cast<float> (idx)));
        syncFromParams();
    };
    auto toggleBool = [this] (const char* id)
    {
        if (auto* param = audioProcessor.getAPVTS().getParameter (id))
        {
            const bool next = ! (audioProcessor.getAPVTS().getRawParameterValue (id)->load() > 0.5f);
            param->setValueNotifyingHost (next ? 1.0f : 0.0f);
        }
        syncFromParams();
    };

    killDryBtn.onClick   = [toggleBool]() { toggleBool ("killDry"); };
    activeBtn.onClick    = [toggleBool]() { toggleBool ("active"); };
    boothBtn.onClick     = [setChoice]()  { setChoice ("roomType", 0); };
    woodBtn.onClick      = [setChoice]()  { setChoice ("roomType", 1); };
    chamberBtn.onClick   = [setChoice]()  { setChoice ("roomType", 2); };
    hlfInBtn.onClick     = [toggleBool]() { toggleBool ("hlfIn"); };
    shelfInBtn.onClick   = [toggleBool]() { toggleBool ("shelfIn"); };
    shelfFlatBtn.onClick = [this]()       { resetShelfFlat(); };

    for (auto* b : { &killDryBtn, &activeBtn, &boothBtn, &woodBtn, &chamberBtn,
                     &hlfInBtn, &shelfInBtn, &shelfFlatBtn })
        addAndMakeVisible (*b);

    syncFromParams();
    startTimerHz (30);
}

BarloStudioRoomAudioProcessorEditor::~BarloStudioRoomAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BarloStudioRoomAudioProcessorEditor::configureKnob (juce::Slider& knob, double defaultVal,
                                                         const juce::String& suffix,
                                                         juce::Colour capCol, int numDetents)
{
    knob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    knob.setDoubleClickReturnValue (true, defaultVal);
    knob.setPopupDisplayEnabled (true, true, this);
    if (suffix.isNotEmpty())
        knob.setTextValueSuffix (suffix);
    knob.getProperties().set ("capColour", capCol.toString());
    if (numDetents > 1)
        knob.getProperties().set ("numDetents", numDetents);
    knob.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                              juce::MathConstants<float>::pi * 2.75f,
                              true);
}

void BarloStudioRoomAudioProcessorEditor::configureShelfFader (juce::Slider& fader)
{
    fader.setSliderStyle (juce::Slider::LinearVertical);
    fader.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    fader.setDoubleClickReturnValue (true, 0.0);
    fader.setPopupDisplayEnabled (true, true, this);
    fader.setTextValueSuffix (" dB");
    fader.setVelocityBasedMode (false);
}

void BarloStudioRoomAudioProcessorEditor::stylePillButton (juce::TextButton& btn, juce::Colour onBg, juce::Colour onText)
{
    btn.setClickingTogglesState (false);
    btn.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff22252b));
    btn.setColour (juce::TextButton::buttonOnColourId, onBg);
    btn.setColour (juce::TextButton::textColourOffId, juce::Colour (0xffb7bec9));
    btn.setColour (juce::TextButton::textColourOnId, onText);
}

void BarloStudioRoomAudioProcessorEditor::resetShelfFlat()
{
    auto& apvts = audioProcessor.getAPVTS();
    for (const char* id : { "shelfLow666", "shelfHigh666" })
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
    syncFromParams();
}

void BarloStudioRoomAudioProcessorEditor::syncFromParams()
{
    auto& apvts = audioProcessor.getAPVTS();

    roomType   = juce::jlimit (0, 2, static_cast<int> (std::round (apvts.getRawParameterValue ("roomType")->load())));
    hlfIn      = (apvts.getRawParameterValue ("hlfIn")->load() > 0.5f);
    lowCutIdx  = juce::jlimit (0, 10, static_cast<int> (std::round (apvts.getRawParameterValue ("hlfLowCut")->load())));
    highCutIdx = juce::jlimit (0, 10, static_cast<int> (std::round (apvts.getRawParameterValue ("hlfHighCut")->load())));
    shelfIn    = (apvts.getRawParameterValue ("shelfIn")->load() > 0.5f);
    killDry    = (apvts.getRawParameterValue ("killDry")->load() > 0.5f);
    isActive   = (apvts.getRawParameterValue ("active")->load() > 0.5f);

    boothBtn.setToggleState   (roomType == 0, juce::dontSendNotification);
    woodBtn.setToggleState    (roomType == 1, juce::dontSendNotification);
    chamberBtn.setToggleState (roomType == 2, juce::dontSendNotification);

    hlfInBtn.setToggleState (hlfIn, juce::dontSendNotification);
    hlfInBtn.setButtonText  (hlfIn ? "IN" : "OUT");
    lowCutKnob.setEnabled   (hlfIn);
    highCutKnob.setEnabled  (hlfIn);

    shelfInBtn.setToggleState  (shelfIn, juce::dontSendNotification);
    shelfInBtn.setButtonText   (shelfIn ? "IN" : "OUT");
    shelfLowSlider.setEnabled  (shelfIn);
    shelfHighSlider.setEnabled (shelfIn);

    killDryBtn.setToggleState (killDry, juce::dontSendNotification);
    mixKnob.setEnabled        (! killDry);

    activeBtn.setToggleState (isActive, juce::dontSendNotification);
    activeBtn.setButtonText  (isActive ? "ACTIVE" : "BYPASS");

    repaint();
}

void BarloStudioRoomAudioProcessorEditor::timerCallback()
{
    auto& apvts = audioProcessor.getAPVTS();

    const int  pRt   = juce::jlimit (0, 2, static_cast<int> (std::round (apvts.getRawParameterValue ("roomType")->load())));
    const bool pHlf  = (apvts.getRawParameterValue ("hlfIn")->load() > 0.5f);
    const int  pLc   = juce::jlimit (0, 10, static_cast<int> (std::round (apvts.getRawParameterValue ("hlfLowCut")->load())));
    const int  pHc   = juce::jlimit (0, 10, static_cast<int> (std::round (apvts.getRawParameterValue ("hlfHighCut")->load())));
    const bool pSh   = (apvts.getRawParameterValue ("shelfIn")->load() > 0.5f);
    const bool pKd   = (apvts.getRawParameterValue ("killDry")->load() > 0.5f);
    const bool pAct  = (apvts.getRawParameterValue ("active")->load() > 0.5f);

    bool needsRepaint = false;
    if (pRt != roomType || pHlf != hlfIn || pLc != lowCutIdx || pHc != highCutIdx ||
        pSh != shelfIn || pKd != killDry || pAct != isActive)
    {
        syncFromParams();
        needsRepaint = true;
    }

    const float rawSq = juce::jlimit (0.0f, 1.0f, -audioProcessor.getLiveSquashGrDb() / 12.0f);
    const float nextSq = (rawSq > displaySquash) ? (displaySquash + 0.45f * (rawSq - displaySquash))
                                                 : (displaySquash * 0.85f);
    if (std::abs (nextSq - displaySquash) > 0.004f)
    {
        displaySquash = nextSq;
        needsRepaint = true;
    }

    if (needsRepaint)
        repaint();
}

void BarloStudioRoomAudioProcessorEditor::paint (juce::Graphics& g)
{
    const float w = static_cast<float> (getWidth());
    const float h = static_cast<float> (getHeight());
    auto& apvts = audioProcessor.getAPVTS();

    // 1. Warm Dark Walnut-Slate Studio Chassis (matches Studio Strip 69 family!)
    juce::ColourGradient bgGrad (juce::Colour (0xff24211e), 0.0f, 0.0f,
                                 juce::Colour (0xff111215), 0.0f, h, false);
    g.setGradientFill (bgGrad);
    g.fillAll();

    g.setColour (juce::Colour (0xff07080a));
    g.drawRoundedRectangle (4.0f, 4.0f, w - 8.0f, h - 8.0f, 10.0f, 3.0f);
    g.setColour (juce::Colour (0xffb0853c).withAlpha (0.60f));
    g.drawRoundedRectangle (7.0f, 7.0f, w - 14.0f, h - 14.0f, 8.0f, 1.2f);

    // 2. Top Utility Header Bar
    const auto topBar = juce::Rectangle<float> (16.0f, 14.0f, w - 32.0f, 40.0f);
    g.setColour (juce::Colour (0xff15171c));
    g.fillRoundedRectangle (topBar, 7.0f);
    g.setColour (juce::Colour (0xffb0853c));
    g.drawRoundedRectangle (topBar, 7.0f, 1.2f);

    g.setColour (juce::Colour (0xfff7e3b2));
    g.setFont (juce::Font (juce::FontOptions (16.5f, juce::Font::bold)));
    g.drawText ("DR. BARLO  STUDIO ROOM", 28, 14, 290, 40, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xffa2aab6));
    g.setFont (juce::Font (juce::FontOptions (10.0f, juce::Font::bold)));
    g.drawText ("16-CH HADAMARD FDN + GEOMETRIC ER  |  0-LATENCY  |  WET-ONLY HLF-3C & 666 Hz",
                275, 14, 465, 40, juce::Justification::centred);

    auto drawBay = [&] (juce::Rectangle<float> r, const juce::String& title, juce::Colour accent, bool enabled)
    {
        g.setColour (juce::Colour (0xff191c22));
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (enabled ? accent.withAlpha (0.72f) : juce::Colour (0xff3c414a));
        g.drawRoundedRectangle (r, 7.0f, 1.4f);

        auto hdr = r.withHeight (32.0f);
        g.setColour (accent.withAlpha (enabled ? 0.22f : 0.08f));
        g.fillRoundedRectangle (hdr, 7.0f);
        g.setColour (juce::Colour (0xff2e333c));
        g.drawHorizontalLine (static_cast<int> (hdr.getBottom()), r.getX() + 4.0f, r.getRight() - 4.0f);

        g.setColour (enabled ? juce::Colour (0xfff3f0e6) : juce::Colour (0xff787e88));
        g.setFont (juce::Font (juce::FontOptions (11.2f, juce::Font::bold)));
        g.drawText (title, static_cast<int> (r.getX()) + 10, static_cast<int> (r.getY()),
                    static_cast<int> (r.getWidth()) - 52, 32, juce::Justification::centredLeft);
    };

    const auto bayRoom  = juce::Rectangle<float> (16.0f,  64.0f, 336.0f, 352.0f);
    const auto bayHlf   = juce::Rectangle<float> (362.0f, 64.0f, 224.0f, 352.0f);
    const auto bayShelf = juce::Rectangle<float> (596.0f, 64.0f, 308.0f, 352.0f);

    drawBay (bayRoom,  "1. STUDIO ROOM ENGINE",         juce::Colour (0xffd48926), isActive);
    drawBay (bayHlf,   "2. PULTEC HLF-3C (WET)",        juce::Colour (0xff2d82c4), hlfIn);
    drawBay (bayShelf, "3. 666 Hz WET SHELF & MIX",     juce::Colour (0xff2f9958), isActive);

    // --- BAY 1: ROOM LABELS & LIVE VALUES ---
    const float szVal  = apvts.getRawParameterValue ("roomSize")->load();
    const float decVal = apvts.getRawParameterValue ("decaySec")->load();
    const float pdVal  = apvts.getRawParameterValue ("preDelayMs")->load();
    const float dmpVal = apvts.getRawParameterValue ("dampingPct")->load();
    const float etVal  = apvts.getRawParameterValue ("erTailPct")->load();
    const float sqVal  = apvts.getRawParameterValue ("squashPct")->load();

    auto drawKnobCaption = [&] (const juce::Slider& s, const juce::String& name, const juce::String& valStr, juce::Colour valCol, float alpha = 1.0f)
    {
        g.setFont (juce::Font (juce::FontOptions (10.2f, juce::Font::bold)));
        g.setColour (juce::Colour (0xffe8e4d8).withAlpha (alpha));
        g.drawText (name, s.getX() - 8, s.getBottom() + 1, s.getWidth() + 16, 14, juce::Justification::centred);
        g.setFont (juce::Font (juce::FontOptions (9.4f, juce::Font::bold)));
        g.setColour (valCol.withAlpha (alpha));
        g.drawText (valStr, s.getX() - 8, s.getBottom() + 15, s.getWidth() + 16, 13, juce::Justification::centred);
    };

    const juce::Colour goldVal (0xffffcb74);
    const juce::Colour blueVal (0xff9bc8f0);
    const juce::Colour redVal  (0xffff9090);

    drawKnobCaption (sizeKnob,     "SIZE",     juce::String (static_cast<int> (std::round (szVal))) + "%", goldVal);
    drawKnobCaption (decayKnob,    "DECAY",    juce::String (decVal, 2) + " s",                             goldVal);
    drawKnobCaption (preDelayKnob, "PREDELAY", juce::String (static_cast<int> (std::round (pdVal))) + " ms", blueVal);
    drawKnobCaption (dampingKnob,  "DAMPING",  juce::String (static_cast<int> (std::round (dmpVal))) + "%", juce::Colour (0xff9ee0b8));
    drawKnobCaption (erTailKnob,   "ER / TAIL", juce::String (static_cast<int> (std::round (etVal))) + "%", juce::Colour (0xffd5dbe4));
    drawKnobCaption (squashKnob,   "SQUASH",   juce::String (static_cast<int> (std::round (sqVal))) + "%", redVal);

    // Squash GR Bar inside Bay 1 footer
    const auto sqBar = juce::Rectangle<float> (28.0f, 378.0f, 312.0f, 26.0f);
    g.setColour (juce::Colour (0xff12151a));
    g.fillRoundedRectangle (sqBar, 4.0f);
    g.setColour (juce::Colour (0xff484d57));
    g.drawRoundedRectangle (sqBar, 4.0f, 1.0f);
    g.setFont (juce::Font (juce::FontOptions (9.4f, juce::Font::bold)));
    g.setColour (juce::Colour (0xffa8b0bc));
    g.drawText ("SQUASH GR:", juce::Rectangle<float> (sqBar.getX() + 8.0f, sqBar.getY(), 72.0f, sqBar.getHeight()), juce::Justification::centredLeft);

    for (int i = 0; i < 12; ++i)
    {
        const float sx = sqBar.getX() + 84.0f + static_cast<float> (i) * 18.0f;
        const float sy = sqBar.getY() + 6.0f;
        const float thresh = (static_cast<float> (i) + 0.5f) / 12.0f;
        const bool lit = (displaySquash >= thresh);
        const juce::Colour c = (i >= 8) ? juce::Colour (0xffff4d2e) : juce::Colour (0xffffbd42);
        g.setColour (lit ? c : juce::Colour (0xff272b33));
        g.fillRoundedRectangle (sx, sy, 14.0f, 14.0f, 2.0f);
    }

    // --- BAY 2: PULTEC HLF-3C CLASSIC BLUE FACEPLATE ---
    const float hlfAlpha = hlfIn ? 1.0f : 0.38f;
    const auto pultecFace = juce::Rectangle<float> (372.0f, 106.0f, 204.0f, 298.0f);
    juce::ColourGradient pultecGrad (juce::Colour (0xff214b70).withAlpha (hlfAlpha), pultecFace.getX(), pultecFace.getY(),
                                     juce::Colour (0xff132a40).withAlpha (hlfAlpha), pultecFace.getX(), pultecFace.getBottom(), false);
    g.setGradientFill (pultecGrad);
    g.fillRoundedRectangle (pultecFace, 6.0f);
    g.setColour (juce::Colour (0xff4d7fa8).withAlpha (0.65f * hlfAlpha));
    g.drawRoundedRectangle (pultecFace, 6.0f, 1.2f);

    static constexpr std::array<const char*, 11> kLcLabels = {
        "OFF", "50 Hz", "80 Hz", "100 Hz", "150 Hz", "250 Hz", "500 Hz", "750 Hz", "1 kHz", "1.5 kHz", "2 kHz"
    };
    static constexpr std::array<const char*, 11> kHcLabels = {
        "OFF", "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz", "6 kHz", "8 kHz", "10 kHz", "12 kHz", "15 kHz"
    };

    g.setFont (juce::Font (juce::FontOptions (9.6f, juce::Font::bold)));
    g.setColour (juce::Colour (0xffe8eef5).withAlpha (hlfAlpha));
    g.drawText ("PASSIVE 12 dB/OCT LC FILTERS",
                juce::Rectangle<float> (pultecFace.getX(), pultecFace.getY() + 8.0f, pultecFace.getWidth(), 14.0f),
                juce::Justification::centred);

    drawKnobCaption (lowCutKnob,  "LOW CUT (HPF)",  kLcLabels[static_cast<size_t> (lowCutIdx)],  juce::Colour (0xffffd67a), hlfAlpha);
    drawKnobCaption (highCutKnob, "HIGH CUT (LPF)", kHcLabels[static_cast<size_t> (highCutIdx)], juce::Colour (0xffffd67a), hlfAlpha);

    const auto hlfSpec = juce::Rectangle<float> (382.0f, 362.0f, 184.0f, 32.0f);
    g.setColour (juce::Colour (0xff0e1b29));
    g.fillRoundedRectangle (hlfSpec, 4.0f);
    g.setColour (juce::Colour (0xff4d7fa8).withAlpha (0.5f));
    g.drawRoundedRectangle (hlfSpec, 4.0f, 1.0f);
    g.setFont (juce::Font (juce::FontOptions (9.6f, juce::Font::bold)));
    g.setColour (juce::Colour (0xfff6e2b8).withAlpha (hlfAlpha));
    const juce::String hlfRead = "BAND: " + juce::String (kLcLabels[static_cast<size_t> (lowCutIdx)])
                               + "  -  " + juce::String (kHcLabels[static_cast<size_t> (highCutIdx)]);
    g.drawText (hlfRead, hlfSpec, juce::Justification::centred);

    // --- BAY 3: 666 Hz WET SPLIT SHELF + MASTER MIX ---
    const float shAlpha = shelfIn ? 1.0f : 0.38f;
    const float shLo = apvts.getRawParameterValue ("shelfLow666")->load();
    const float shHi = apvts.getRawParameterValue ("shelfHigh666")->load();

    // Scale grid behind 666 Hz faders
    const float gridTop = static_cast<float> (shelfLowSlider.getY() + StudioRoomLookAndFeel::kThumbRadius);
    const float gridBot = static_cast<float> (shelfLowSlider.getBottom() - StudioRoomLookAndFeel::kThumbRadius);
    const std::array<int, 5> marks = { 12, 6, 0, -6, -12 };
    g.setFont (juce::Font (juce::FontOptions (9.2f, juce::Font::bold)));
    for (size_t i = 0; i < marks.size(); ++i)
    {
        const float frac = static_cast<float> (i) / static_cast<float> (marks.size() - 1);
        const float yPos = gridTop + frac * (gridBot - gridTop);
        g.setColour ((marks[i] == 0 ? juce::Colour (0xff7e8591) : juce::Colour (0xff2e323a)).withAlpha (shAlpha));
        g.drawHorizontalLine (static_cast<int> (std::round (yPos)), 634.0f, 756.0f);
        g.setColour ((marks[i] == 0 ? juce::Colour (0xfff4f1e6) : juce::Colour (0xff8c939f)).withAlpha (shAlpha));
        g.drawText ((marks[i] > 0 ? "+" : "") + juce::String (marks[i]),
                    602, static_cast<int> (std::round (yPos)) - 6, 28, 12, juce::Justification::centredRight);
    }

    g.setFont (juce::Font (juce::FontOptions (10.2f, juce::Font::bold)));
    g.setColour (juce::Colour (0xffffb84d).withAlpha (shAlpha));
    g.drawText ("<666", shelfLowSlider.getX() - 6,  shelfLowSlider.getBottom() + 4,  shelfLowSlider.getWidth() + 12, 15, juce::Justification::centred);
    g.drawText ("666>", shelfHighSlider.getX() - 6, shelfHighSlider.getBottom() + 4, shelfHighSlider.getWidth() + 12, 15, juce::Justification::centred);
    g.setFont (juce::Font (juce::FontOptions (9.2f, juce::Font::bold)));
    g.setColour (juce::Colour (0xffd8dde5).withAlpha (shAlpha));
    g.drawText ((shLo >= 0.0f ? "+" : "") + juce::String (shLo, 1) + " dB",
                shelfLowSlider.getX() - 8, shelfLowSlider.getBottom() + 19, shelfLowSlider.getWidth() + 16, 13, juce::Justification::centred);
    g.drawText ((shHi >= 0.0f ? "+" : "") + juce::String (shHi, 1) + " dB",
                shelfHighSlider.getX() - 8, shelfHighSlider.getBottom() + 19, shelfHighSlider.getWidth() + 16, 13, juce::Justification::centred);

    // Vertical divider inside Bay 3 between 666 Shelf & Mix/Width/Out
    g.setColour (juce::Colour (0xff3a404a));
    g.drawVerticalLine (770, 108.0f, 404.0f);

    const float wVal   = apvts.getRawParameterValue ("widthPct")->load();
    const float mixVal = apvts.getRawParameterValue ("mixPct")->load();
    const float outVal = apvts.getRawParameterValue ("outDb")->load();

    drawKnobCaption (widthKnob, "WIDTH", juce::String (static_cast<int> (std::round (wVal))) + "%", blueVal);
    drawKnobCaption (mixKnob,   killDry ? "WET ONLY" : "MIX",
                     killDry ? "100%" : (juce::String (static_cast<int> (std::round (mixVal))) + "%"),
                     goldVal, killDry ? 0.45f : 1.0f);
    drawKnobCaption (outKnob,   "OUT LVL", (outVal >= 0.0f ? "+" : "") + juce::String (outVal, 1) + " dB", juce::Colour (0xffd5dbe4));

    // 3. Bottom Live Signal Flow Footer Bar
    const auto flowBar = juce::Rectangle<float> (16.0f, 426.0f, w - 32.0f, 26.0f);
    g.setColour (juce::Colour (0xff15171c));
    g.fillRoundedRectangle (flowBar, 6.0f);
    g.setColour (juce::Colour (0xffb0853c));
    g.drawRoundedRectangle (flowBar, 6.0f, 1.0f);

    const juce::String rtName = (roomType == 0) ? "BOOTH" : ((roomType == 1) ? "WOOD ROOM" : "CHAMBER");
    juce::String flowStr = "WET PATH:  PREDELAY -> [" + rtName + " 16-CH FDN + ER]";
    if (sqVal > 0.5f) flowStr += " -> [SQUASH]";
    if (hlfIn)        flowStr += " -> [HLF-3C " + juce::String (kLcLabels[static_cast<size_t> (lowCutIdx)]) + "/" + juce::String (kHcLabels[static_cast<size_t> (highCutIdx)]) + "]";
    if (shelfIn)      flowStr += " -> [666 Hz]";
    flowStr += killDry ? " -> 100% WET (FX SEND)" : " -> + DRY (UNTOUCHED) -> OUT";

    g.setColour (isActive ? juce::Colour (0xfff7e3b2) : juce::Colour (0xff8a8372));
    g.setFont (juce::Font (juce::FontOptions (9.9f, juce::Font::bold)));
    g.drawText (isActive ? flowStr : "TRUE BYPASS  (CLICK ACTIVE TO ENGAGE)",
                flowBar.toNearestInt(), juce::Justification::centred);
}

void BarloStudioRoomAudioProcessorEditor::resized()
{
    // Top Utility Bar
    killDryBtn.setBounds (746, 22, 76, 24);
    activeBtn.setBounds  (828, 22, 66, 24);

    // Bay 1: Studio Room Engine
    boothBtn.setBounds   (28,  106, 94,  24);
    woodBtn.setBounds    (128, 106, 112, 24);
    chamberBtn.setBounds (246, 106, 94,  24);

    const int kSz = 74;
    sizeKnob.setBounds     (38,  146, kSz, kSz);
    decayKnob.setBounds    (147, 146, kSz, kSz);
    preDelayKnob.setBounds (256, 146, kSz, kSz);

    dampingKnob.setBounds  (38,  262, kSz, kSz);
    erTailKnob.setBounds   (147, 262, kSz, kSz);
    squashKnob.setBounds   (256, 262, kSz, kSz);

    // Bay 2: Pultec HLF-3C (WET-ONLY)
    hlfInBtn.setBounds    (542, 69, 36, 22);
    lowCutKnob.setBounds  (432, 134, 84, 84);
    highCutKnob.setBounds (432, 248, 84, 84);

    // Bay 3: 666 Hz Split Shelf (WET-ONLY) & Master Mix/Width/Out
    shelfInBtn.setBounds      (860, 69,  36, 22);
    shelfFlatBtn.setBounds    (656, 106, 66, 22);
    shelfLowSlider.setBounds  (638, 140, 48, 224);
    shelfHighSlider.setBounds (702, 140, 48, 224);

    const int mSz = 66;
    widthKnob.setBounds (804, 110, mSz, mSz);
    mixKnob.setBounds   (804, 210, mSz, mSz);
    outKnob.setBounds   (804, 310, mSz, mSz);
}
