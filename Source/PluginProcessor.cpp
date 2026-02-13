#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
AudioPluginAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // === REVERB ===
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbSize", 1 }, "Reverb Size",
        0.0f, 1.0f, 0.7f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "reverbDamping", 1 }, "Reverb Damping",
        0.0f, 1.0f, 0.5f));

    // === MOD ENGINE ===
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "modCharacter", 1 }, "Mod Character",
        0.0f, 1.0f, 0.33f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "modRate", 1 }, "Mod Rate",
        juce::NormalisableRange<float> (0.01f, 20.0f, 0.0f, 0.3f),
        1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "modDepth", 1 }, "Mod Depth",
        0.0f, 1.0f, 0.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "modFeedback", 1 }, "Mod Feedback",
        -1.0f, 1.0f, 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "modWidth", 1 }, "Mod Width",
        0.0f, 1.0f, 0.7f));

    // === RESONANT FILTER ===
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterCutoff", 1 }, "Filter Cutoff",
        juce::NormalisableRange<float> (20.0f, 20000.0f, 0.0f, 0.25f),
        2000.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterResonance", 1 }, "Filter Resonance",
        0.0f, 1.0f, 0.0f));

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "filterMode", 1 }, "Filter Mode",
        juce::StringArray { "LP", "BP", "HP" }, 0));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "filterLfoAmount", 1 }, "Filter LFO Amount",
        0.0f, 1.0f, 0.0f));

    // === OTT ===
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "ottAmount", 1 }, "OTT Amount",
        0.0f, 1.0f, 0.0f));

    // === BYPASS TOGGLES ===
    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "reverbBypass", 1 }, "Reverb Bypass", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "modBypass", 1 }, "Mod Bypass", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "filterBypass", 1 }, "Filter Bypass", false));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "ottBypass", 1 }, "OTT Bypass", false));

    // === GLOBAL ===
    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "dryWet", 1 }, "Dry/Wet",
        0.0f, 1.0f, 1.0f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "outputGain", 1 }, "Output Gain",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f),
        0.0f));

    return { params.begin(), params.end() };
}

//==============================================================================
AudioPluginAudioProcessor::AudioPluginAudioProcessor()
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "Parameters", createParameterLayout())
{
}

AudioPluginAudioProcessor::~AudioPluginAudioProcessor()
{
}

//==============================================================================
const juce::String AudioPluginAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool AudioPluginAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool AudioPluginAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double AudioPluginAudioProcessor::getTailLengthSeconds() const
{
    return 3.0;
}

int AudioPluginAudioProcessor::getNumPrograms()
{
    return 1;
}

int AudioPluginAudioProcessor::getCurrentProgram()
{
    return 0;
}

void AudioPluginAudioProcessor::setCurrentProgram (int index)
{
    juce::ignoreUnused (index);
}

const juce::String AudioPluginAudioProcessor::getProgramName (int index)
{
    juce::ignoreUnused (index);
    return {};
}

void AudioPluginAudioProcessor::changeProgramName (int index, const juce::String& newName)
{
    juce::ignoreUnused (index, newName);
}

//==============================================================================
void AudioPluginAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (getTotalNumOutputChannels());

    reverb.prepare (spec);
    modEngine.prepare (spec);
    resonantFilter.prepare (spec);
    ottCompressor.prepare (spec);
    dryWetMixer.prepare (spec);
    outputGain.prepare (spec);
    outputGain.setRampDurationSeconds (0.02);
}

void AudioPluginAudioProcessor::releaseResources()
{
    reverb.reset();
    modEngine.reset();
    resonantFilter.reset();
    ottCompressor.reset();
    dryWetMixer.reset();
    outputGain.reset();
}

bool AudioPluginAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
   #endif

    return true;
  #endif
}

void AudioPluginAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto totalNumInputChannels  = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    // Read all parameters
    float reverbSize      = *apvts.getRawParameterValue ("reverbSize");
    float reverbDamping   = *apvts.getRawParameterValue ("reverbDamping");
    float modCharacter    = *apvts.getRawParameterValue ("modCharacter");
    float modRate         = *apvts.getRawParameterValue ("modRate");
    float modDepth        = *apvts.getRawParameterValue ("modDepth");
    float modFeedback     = *apvts.getRawParameterValue ("modFeedback");
    float modWidth        = *apvts.getRawParameterValue ("modWidth");
    float filterCutoff    = *apvts.getRawParameterValue ("filterCutoff");
    float filterResonance = *apvts.getRawParameterValue ("filterResonance");
    float filterMode      = *apvts.getRawParameterValue ("filterMode");
    float filterLfoAmount = *apvts.getRawParameterValue ("filterLfoAmount");
    float ottAmount       = *apvts.getRawParameterValue ("ottAmount");
    bool  reverbBypassed  = *apvts.getRawParameterValue ("reverbBypass") > 0.5f;
    bool  modBypassed     = *apvts.getRawParameterValue ("modBypass") > 0.5f;
    bool  filterBypassed  = *apvts.getRawParameterValue ("filterBypass") > 0.5f;
    bool  ottBypassed     = *apvts.getRawParameterValue ("ottBypass") > 0.5f;
    float dryWet          = *apvts.getRawParameterValue ("dryWet");
    float outGainDb       = *apvts.getRawParameterValue ("outputGain");

    // 1. Dry/Wet: capture dry signal
    juce::dsp::AudioBlock<float> block (buffer);
    dryWetMixer.setWetMixProportion (dryWet);
    dryWetMixer.pushDrySamples (block);

    // 2. Reverb (100% wet internally)
    if (! reverbBypassed)
    {
        juce::dsp::Reverb::Parameters reverbParams;
        reverbParams.roomSize   = reverbSize;
        reverbParams.damping    = reverbDamping;
        reverbParams.wetLevel   = 1.0f;
        reverbParams.dryLevel   = 0.0f;
        reverbParams.width      = 1.0f;
        reverbParams.freezeMode = 0.0f;
        reverb.setParameters (reverbParams);

        juce::dsp::ProcessContextReplacing<float> reverbContext (block);
        reverb.process (reverbContext);
    }

    // 3. Mod Engine
    if (! modBypassed)
    {
        modEngine.setCharacter (modCharacter);
        modEngine.setRate (modRate);
        modEngine.setDepth (modDepth);
        modEngine.setFeedback (modFeedback);
        modEngine.setWidth (modWidth);
        modEngine.process (buffer);
    }

    // 4. Resonant Filter (synced to mod engine LFO)
    if (! filterBypassed)
    {
        resonantFilter.setCutoff (filterCutoff);
        resonantFilter.setResonance (filterResonance);
        resonantFilter.setMode (static_cast<int> (filterMode));
        resonantFilter.setLfoAmount (filterLfoAmount);
        resonantFilter.process (buffer, modEngine.getCurrentLfoValue());
    }

    // 5. OTT Compressor
    if (! ottBypassed)
    {
        ottCompressor.setAmount (ottAmount);
        ottCompressor.process (buffer);
    }

    // 6. Dry/Wet mix
    dryWetMixer.mixWetSamples (block);

    // 7. Output Gain
    outputGain.setGainDecibels (outGainDb);
    juce::dsp::ProcessContextReplacing<float> gainContext (block);
    outputGain.process (gainContext);
}

//==============================================================================
bool AudioPluginAudioProcessor::hasEditor() const
{
    return true;
}

juce::AudioProcessorEditor* AudioPluginAudioProcessor::createEditor()
{
    return new AudioPluginAudioProcessorEditor (*this);
}

//==============================================================================
void AudioPluginAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void AudioPluginAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioPluginAudioProcessor();
}
