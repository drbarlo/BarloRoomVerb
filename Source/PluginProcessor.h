#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "StudioRoomDSP.h"
#include <atomic>
#include <memory>

class BarloStudioRoomAudioProcessor : public juce::AudioProcessor
{
public:
    BarloStudioRoomAudioProcessor();
    ~BarloStudioRoomAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    float getLiveSquashGrDb() const noexcept { return squashGrAtomic.load (std::memory_order_relaxed); }

private:
    juce::AudioProcessorValueTreeState apvts;

    // Room parameters
    std::atomic<float>* roomTypeParam  = nullptr; // 0=BOOTH, 1=WOOD ROOM, 2=CHAMBER
    std::atomic<float>* sizeParam      = nullptr; // 50..150 %
    std::atomic<float>* decayParam     = nullptr; // 0.20..3.50 s
    std::atomic<float>* preDelayParam  = nullptr; // 0..120 ms
    std::atomic<float>* dampingParam   = nullptr; // 0..100 %
    std::atomic<float>* erTailParam    = nullptr; // 0..100 %
    std::atomic<float>* squashParam    = nullptr; // 0..100 %

    // Pultec HLF-3C parameters (WET-ONLY)
    std::atomic<float>* hlfInParam     = nullptr;
    std::atomic<float>* lowCutParam    = nullptr; // 0..10
    std::atomic<float>* highCutParam   = nullptr; // 0..10

    // 666 Hz Split Shelf parameters (WET-ONLY)
    std::atomic<float>* shelfInParam   = nullptr;
    std::atomic<float>* shelfLowParam  = nullptr; // -12..+12 dB
    std::atomic<float>* shelfHighParam = nullptr; // -12..+12 dB

    // Output & Mix parameters
    std::atomic<float>* widthParam     = nullptr; // 0..140 %
    std::atomic<float>* mixParam       = nullptr; // 0..100 %
    std::atomic<float>* killDryParam   = nullptr; // bool
    std::atomic<float>* outDbParam     = nullptr; // -18..+12 dB
    std::atomic<float>* activeParam    = nullptr; // bool

    // Parameter smoothers (click-free automation!)
    juce::SmoothedValue<float> smoothSize;
    juce::SmoothedValue<float> smoothDecay;
    juce::SmoothedValue<float> smoothPreDelay;
    juce::SmoothedValue<float> smoothDamping;
    juce::SmoothedValue<float> smoothErTail;
    juce::SmoothedValue<float> smoothSquash;
    juce::SmoothedValue<float> smoothShelfLow;
    juce::SmoothedValue<float> smoothShelfHigh;
    juce::SmoothedValue<float> smoothWidth;
    juce::SmoothedValue<float> smoothMix;
    juce::SmoothedValue<float> smoothOutGain;
    juce::SmoothedValue<float> smoothBypassMix;

    BarloStudioRoomEngine engine;
    juce::AudioBuffer<float> dryBuffer;
    std::atomic<float> squashGrAtomic { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BarloStudioRoomAudioProcessor)
};
