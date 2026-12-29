#include "PluginProcessor.h"
#include "PluginEditor.h"

BarloStudioRoomAudioProcessor::BarloStudioRoomAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    roomTypeParam  = apvts.getRawParameterValue ("roomType");
    sizeParam      = apvts.getRawParameterValue ("roomSize");
    decayParam     = apvts.getRawParameterValue ("decaySec");
    preDelayParam  = apvts.getRawParameterValue ("preDelayMs");
    dampingParam   = apvts.getRawParameterValue ("dampingPct");
    erTailParam    = apvts.getRawParameterValue ("erTailPct");
    squashParam    = apvts.getRawParameterValue ("squashPct");

    hlfInParam     = apvts.getRawParameterValue ("hlfIn");
    lowCutParam    = apvts.getRawParameterValue ("hlfLowCut");
    highCutParam   = apvts.getRawParameterValue ("hlfHighCut");

    shelfInParam   = apvts.getRawParameterValue ("shelfIn");
    shelfLowParam  = apvts.getRawParameterValue ("shelfLow666");
    shelfHighParam = apvts.getRawParameterValue ("shelfHigh666");

    widthParam     = apvts.getRawParameterValue ("widthPct");
    mixParam       = apvts.getRawParameterValue ("mixPct");
    killDryParam   = apvts.getRawParameterValue ("killDry");
    outDbParam     = apvts.getRawParameterValue ("outDb");
    activeParam    = apvts.getRawParameterValue ("active");
}

juce::AudioProcessorValueTreeState::ParameterLayout BarloStudioRoomAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // 1. Studio Room Engine
    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID ("roomType", 1),
        "Room Type",
        juce::StringArray { "BOOTH", "WOOD ROOM", "CHAMBER" },
        1)); // Default: WOOD ROOM

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("roomSize", 1), "Room Size",
        juce::NormalisableRange<float> (50.0f, 150.0f, 0.5f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("decaySec", 1), "Decay Time",
        juce::NormalisableRange<float> (0.20f, 3.50f, 0.01f, 0.65f), 0.78f,
        juce::AudioParameterFloatAttributes().withLabel ("s")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("preDelayMs", 1), "Pre-Delay",
        juce::NormalisableRange<float> (0.0f, 120.0f, 0.5f), 22.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("dampingPct", 1), "HF Damping",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 48.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("erTailPct", 1), "ER / Tail Balance",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 48.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("squashPct", 1), "Room Squash",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    // 2. Pultec HLF-3C (WET-ONLY) - Default: 500 Hz Low Cut & 8 kHz High Cut!
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("hlfIn", 1), "Pultec HLF-3C In", true));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID ("hlfLowCut", 1),
        "HLF Low Cut",
        juce::StringArray { "OFF", "50 Hz", "80 Hz", "100 Hz", "150 Hz", "250 Hz", "500 Hz", "750 Hz", "1 kHz", "1.5 kHz", "2 kHz" },
        6)); // Default: 500 Hz

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID ("hlfHighCut", 1),
        "HLF High Cut",
        juce::StringArray { "OFF", "1.5 kHz", "2 kHz", "3 kHz", "4 kHz", "5 kHz", "6 kHz", "8 kHz", "10 kHz", "12 kHz", "15 kHz" },
        7)); // Default: 8 kHz

    // 3. 666 Hz Split Shelf (WET-ONLY)
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("shelfIn", 1), "666 Hz Shelf In", true));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("shelfLow666", 1), "Wet Low Shelf <666 Hz",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("shelfHigh666", 1), "Wet High Shelf >666 Hz",
        juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    // 4. Stereo Width, Mix & Master
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("widthPct", 1), "Stereo Width",
        juce::NormalisableRange<float> (0.0f, 140.0f, 1.0f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("mixPct", 1), "Dry / Wet Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.5f), 20.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("killDry", 1), "Kill Dry (FX Send)", false));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID ("outDb", 1), "Output Level",
        juce::NormalisableRange<float> (-18.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID ("active", 1), "Active", true));

    return { params.begin(), params.end() };
}

bool BarloStudioRoomAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto mainOut = layouts.getMainOutputChannelSet();
    const auto mainIn  = layouts.getMainInputChannelSet();

    // Supports Mono->Mono, Mono->Stereo (great for mono guitar tracks -> stereo room!), and Stereo->Stereo
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;

    if (mainIn != juce::AudioChannelSet::mono() && mainIn != juce::AudioChannelSet::stereo())
        return false;

    if (mainOut == juce::AudioChannelSet::mono() && mainIn == juce::AudioChannelSet::stereo())
        return false;

    return true;
}

void BarloStudioRoomAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const int numOutCh = juce::jlimit (1, 2, getTotalNumOutputChannels());
    const int maxBlock = std::max (1, samplesPerBlock);

    dryBuffer.setSize (numOutCh, maxBlock, false, true, true);
    engine.prepare (sampleRate);
    setLatencySamples (0); // Zero latency for phase-coherent insert & FX send!

    smoothSize.reset (sampleRate, 0.035);
    smoothSize.setCurrentAndTargetValue (sizeParam->load() * 0.01f);

    smoothDecay.reset (sampleRate, 0.025);
    smoothDecay.setCurrentAndTargetValue (decayParam->load());

    smoothPreDelay.reset (sampleRate, 0.030);
    smoothPreDelay.setCurrentAndTargetValue (preDelayParam->load());

    smoothDamping.reset (sampleRate, 0.020);
    smoothDamping.setCurrentAndTargetValue (dampingParam->load() * 0.01f);

    smoothErTail.reset (sampleRate, 0.020);
    smoothErTail.setCurrentAndTargetValue (erTailParam->load() * 0.01f);

    smoothSquash.reset (sampleRate, 0.020);
    smoothSquash.setCurrentAndTargetValue (squashParam->load() * 0.01f);

    smoothShelfLow.reset (sampleRate, 0.015);
    smoothShelfLow.setCurrentAndTargetValue (shelfLowParam->load());

    smoothShelfHigh.reset (sampleRate, 0.015);
    smoothShelfHigh.setCurrentAndTargetValue (shelfHighParam->load());

    smoothWidth.reset (sampleRate, 0.020);
    smoothWidth.setCurrentAndTargetValue (widthParam->load() * 0.01f);

    smoothMix.reset (sampleRate, 0.020);
    smoothMix.setCurrentAndTargetValue (mixParam->load() * 0.01f);

    smoothOutGain.reset (sampleRate, 0.015);
    smoothOutGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outDbParam->load()));

    smoothBypassMix.reset (sampleRate, 0.012);
    smoothBypassMix.setCurrentAndTargetValue (activeParam->load() > 0.5f ? 1.0f : 0.0f);

    squashGrAtomic.store (0.0f, std::memory_order_relaxed);
}

void BarloStudioRoomAudioProcessor::releaseResources()
{
    engine.reset();
    squashGrAtomic.store (0.0f, std::memory_order_relaxed);
}

void BarloStudioRoomAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                                  juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int numInCh  = getTotalNumInputChannels();
    const int numOutCh = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    if (numSamples == 0 || numInCh == 0 || numOutCh == 0)
        return;

    // If Mono->Stereo, duplicate input channel 0 to channel 1 before processing
    if (numInCh == 1 && numOutCh >= 2)
        buffer.copyFrom (1, 0, buffer, 0, 0, numSamples);

    for (int i = std::max (numInCh, 2); i < numOutCh; ++i)
        buffer.clear (i, 0, numSamples);

    const int roomType   = juce::jlimit (0, 2, static_cast<int> (std::round (roomTypeParam->load())));
    const bool hlfIn     = (hlfInParam->load() > 0.5f);
    const int lowCutIdx  = juce::jlimit (0, 10, static_cast<int> (std::round (lowCutParam->load())));
    const int highCutIdx = juce::jlimit (0, 10, static_cast<int> (std::round (highCutParam->load())));
    const bool shelfIn   = (shelfInParam->load() > 0.5f);
    const bool killDry   = (killDryParam->load() > 0.5f);
    const bool isActive  = (activeParam->load() > 0.5f);

    smoothSize.setTargetValue      (juce::jlimit (0.50f, 1.50f, sizeParam->load() * 0.01f));
    smoothDecay.setTargetValue     (juce::jlimit (0.20f, 3.50f, decayParam->load()));
    smoothPreDelay.setTargetValue  (juce::jlimit (0.0f, 120.0f, preDelayParam->load()));
    smoothDamping.setTargetValue   (juce::jlimit (0.0f, 1.0f, dampingParam->load() * 0.01f));
    smoothErTail.setTargetValue    (juce::jlimit (0.0f, 1.0f, erTailParam->load() * 0.01f));
    smoothSquash.setTargetValue    (juce::jlimit (0.0f, 1.0f, squashParam->load() * 0.01f));
    smoothShelfLow.setTargetValue  (shelfLowParam->load());
    smoothShelfHigh.setTargetValue (shelfHighParam->load());
    smoothWidth.setTargetValue     (juce::jlimit (0.0f, 1.40f, widthParam->load() * 0.01f));
    smoothMix.setTargetValue       (juce::jlimit (0.0f, 1.0f, mixParam->load() * 0.01f));
    smoothOutGain.setTargetValue   (juce::Decibels::decibelsToGain (outDbParam->load()));
    smoothBypassMix.setTargetValue (isActive ? 1.0f : 0.0f);

    const int activeOutCh = juce::jlimit (1, 2, numOutCh);
    const bool needsDryCopy = (! isActive) || smoothBypassMix.isSmoothing();
    if (needsDryCopy && dryBuffer.getNumSamples() >= numSamples && dryBuffer.getNumChannels() >= activeOutCh)
    {
        for (int ch = 0; ch < activeOutCh; ++ch)
            dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);
    }

    float* ptrL = buffer.getWritePointer (0);
    float* ptrR = (activeOutCh > 1) ? buffer.getWritePointer (1) : nullptr;
    float maxGrAbs = 0.0f;

    for (int s = 0; s < numSamples; ++s)
    {
        const float sizeScale  = smoothSize.getNextValue();
        const float decaySec   = smoothDecay.getNextValue();
        const float preDelayMs = smoothPreDelay.getNextValue();
        const float damping01  = smoothDamping.getNextValue();
        const float erTail01   = smoothErTail.getNextValue();
        const float squash01   = smoothSquash.getNextValue();
        const float shelfLoDb  = smoothShelfLow.getNextValue();
        const float shelfHiDb  = smoothShelfHigh.getNextValue();
        const float widthScale = smoothWidth.getNextValue();
        const float mix01      = smoothMix.getNextValue();
        const float outGainLin = smoothOutGain.getNextValue();

        float l = ptrL[s];
        float r = (ptrR != nullptr) ? ptrR[s] : l;

        engine.processStereoSample (l, r, roomType, sizeScale, decaySec, preDelayMs,
                                    damping01, erTail01, squash01,
                                    hlfIn, lowCutIdx, highCutIdx,
                                    shelfIn, shelfLoDb, shelfHiDb,
                                    widthScale, mix01, killDry, outGainLin);

        maxGrAbs = std::max (maxGrAbs, -engine.getLastSquashGrDb());

        if (ptrR != nullptr)
        {
            ptrL[s] = l;
            ptrR[s] = r;
        }
        else
        {
            ptrL[s] = 0.5f * (l + r);
        }
    }

    if (needsDryCopy && dryBuffer.getNumSamples() >= numSamples && dryBuffer.getNumChannels() >= activeOutCh)
    {
        for (int s = 0; s < numSamples; ++s)
        {
            const float wet = smoothBypassMix.getNextValue();
            const float dry = 1.0f - wet;
            for (int ch = 0; ch < activeOutCh; ++ch)
            {
                float* outPtr = buffer.getWritePointer (ch);
                const float* dryPtr = dryBuffer.getReadPointer (ch);
                outPtr[s] = outPtr[s] * wet + dryPtr[s] * dry;
            }
        }
    }
    else
    {
        smoothBypassMix.skip (numSamples);
    }

    squashGrAtomic.store (isActive ? -maxGrAbs : 0.0f, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* BarloStudioRoomAudioProcessor::createEditor()
{
    return new BarloStudioRoomAudioProcessorEditor (*this);
}

void BarloStudioRoomAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void BarloStudioRoomAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BarloStudioRoomAudioProcessor();
}
