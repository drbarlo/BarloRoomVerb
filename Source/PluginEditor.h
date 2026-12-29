#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class StudioRoomLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static constexpr int kThumbRadius = 12;

    int getSliderThumbRadius (juce::Slider&) override { return kThumbRadius; }

    void drawRotarySlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPosProportional,
                           float rotaryStartAngle,
                           float rotaryEndAngle,
                           juce::Slider& slider) override;

    void drawLinearSlider (juce::Graphics& g,
                           int x, int y, int width, int height,
                           float sliderPos,
                           float minSliderPos,
                           float maxSliderPos,
                           const juce::Slider::SliderStyle style,
                           juce::Slider& slider) override;
};

class BarloStudioRoomAudioProcessorEditor : public juce::AudioProcessorEditor,
                                            private juce::Timer
{
public:
    explicit BarloStudioRoomAudioProcessorEditor (BarloStudioRoomAudioProcessor&);
    ~BarloStudioRoomAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureKnob (juce::Slider& knob, double defaultVal, const juce::String& suffix,
                        juce::Colour capCol, int numDetents = 0);
    void configureShelfFader (juce::Slider& fader);
    void stylePillButton (juce::TextButton& btn, juce::Colour onBg, juce::Colour onText = juce::Colours::white);
    void syncFromParams();
    void resetShelfFlat();

    BarloStudioRoomAudioProcessor& audioProcessor;
    StudioRoomLookAndFeel lnf;

    // Top Bar
    juce::TextButton killDryBtn { "KILL DRY" };
    juce::TextButton activeBtn  { "ACTIVE" };

    // Bay 1: Studio Room Engine
    juce::TextButton boothBtn   { "BOOTH" };
    juce::TextButton woodBtn    { "WOOD ROOM" };
    juce::TextButton chamberBtn { "CHAMBER" };
    juce::Slider sizeKnob;
    juce::Slider decayKnob;
    juce::Slider preDelayKnob;
    juce::Slider dampingKnob;
    juce::Slider erTailKnob;
    juce::Slider squashKnob;

    // Bay 2: Pultec HLF-3C (WET-ONLY)
    juce::TextButton hlfInBtn { "IN" };
    juce::Slider lowCutKnob;
    juce::Slider highCutKnob;

    // Bay 3: 666 Hz Split Shelf (WET-ONLY) & Master Mix
    juce::TextButton shelfInBtn   { "IN" };
    juce::TextButton shelfFlatBtn { "FLAT" };
    juce::Slider shelfLowSlider;
    juce::Slider shelfHighSlider;
    juce::Slider widthKnob;
    juce::Slider mixKnob;
    juce::Slider outKnob;

    // Attachments
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sizeAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> decayAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> preDelayAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> dampingAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> erTailAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> squashAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> lowCutAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> highCutAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> shelfLowAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> shelfHighAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> widthAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> mixAttach;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outAttach;

    // Cached UI state
    int   roomType       = 1;
    bool  hlfIn          = true;
    int   lowCutIdx      = 6;
    int   highCutIdx     = 7;
    bool  shelfIn        = true;
    bool  killDry        = false;
    bool  isActive       = true;
    float displaySquash  = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BarloStudioRoomAudioProcessorEditor)
};
