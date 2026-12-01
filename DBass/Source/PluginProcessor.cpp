#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Factory presets. These are TONE APPROXIMATIONS of each player's classic sound
// (compression, drive, blend and EQ only for now - cab, wah and reverb come later).
// Everything is tweakable. Input gain, gate and master are left alone by presets.
static const FactoryPreset factoryPresets[] =
{
    //  group             name                  thr     ratio mkup  drive blend  bass   mid   midHz  treble
    { "Classic Rock",  "Money for Nothing",   -20.0f, 3.0f, 3.0f, 35.0f,  80.0f,  2.0f,  6.0f,  800.0f,  2.0f },
    { "Classic Rock",  "Early Beatles",       -24.0f, 2.5f, 2.0f, 10.0f, 100.0f,  4.0f,  1.0f,  350.0f, -6.0f },
    { "Classic Rock",  "Later Beatles",       -20.0f, 3.0f, 3.0f, 25.0f,  90.0f,  1.0f,  5.0f,  900.0f,  1.0f },
    { "Classic Rock",  "Eagles",              -26.0f, 2.5f, 3.0f,  0.0f, 100.0f,  2.0f,  0.0f,  500.0f, -2.0f },
    { "Classic Rock",  "Led Zeppelin",        -22.0f, 3.5f, 3.0f, 22.0f,  90.0f,  3.0f,  3.0f,  600.0f,  1.0f },
    { "Classic Rock",  "Queen",               -20.0f, 3.0f, 3.0f, 18.0f,  95.0f,  2.0f,  4.0f, 1000.0f,  3.0f },
    { "Classic Rock",  "The Who",             -16.0f, 4.0f, 3.0f, 55.0f,  65.0f,  0.0f,  5.0f, 1500.0f,  7.0f },
    { "Classic Rock",  "Pink Floyd",          -24.0f, 3.0f, 3.0f, 15.0f,  95.0f,  3.0f,  2.0f,  500.0f, -2.0f },
    { "Classic Rock",  "Fleetwood Mac",       -26.0f, 2.5f, 3.0f,  5.0f, 100.0f,  4.0f, -1.0f,  400.0f, -3.0f },
    { "Classic Rock",  "The Police",          -20.0f, 3.5f, 3.0f, 12.0f, 100.0f,  2.0f,  2.0f,  700.0f,  3.0f },

    { "Soul & Funk",   "Motown",              -22.0f, 4.0f, 4.0f,  5.0f, 100.0f,  5.0f, -2.0f,  400.0f, -8.0f },
    { "Soul & Funk",   "Stax Soul",           -22.0f, 3.5f, 3.0f,  8.0f, 100.0f,  4.0f,  1.0f,  500.0f, -4.0f },
    { "Soul & Funk",   "Clean Slap",          -16.0f, 4.0f, 3.0f,  0.0f, 100.0f,  4.0f, -8.0f,  500.0f,  7.0f },
    { "Soul & Funk",   "Chili Peppers",       -14.0f, 5.0f, 3.0f, 30.0f,  75.0f,  3.0f, -3.0f,  600.0f,  6.0f },
    { "Soul & Funk",   "Disco Funk",          -20.0f, 4.0f, 3.0f,  0.0f, 100.0f,  3.0f, -4.0f,  450.0f,  5.0f },

    { "Rock & Metal",  "Rock Grit",           -18.0f, 4.0f, 3.0f, 60.0f,  70.0f,  3.0f,  3.0f,  700.0f,  3.0f },
    { "Rock & Metal",  "Metallica",           -16.0f, 5.0f, 3.0f, 85.0f,  60.0f,  0.0f,  4.0f, 1000.0f,  5.0f },
    { "Rock & Metal",  "Black Sabbath",       -18.0f, 3.0f, 3.0f, 50.0f,  80.0f,  5.0f,  2.0f,  450.0f,  0.0f },
    { "Rock & Metal",  "Iron Maiden",         -14.0f, 5.0f, 3.0f, 45.0f,  70.0f,  1.0f,  5.0f, 1200.0f,  6.0f },
    { "Rock & Metal",  "Rush",                -18.0f, 4.0f, 3.0f, 30.0f,  70.0f,  2.0f,  3.0f,  800.0f,  5.0f },
    { "Rock & Metal",  "Rage Against",        -16.0f, 5.0f, 3.0f, 75.0f,  65.0f,  3.0f,  1.0f,  500.0f,  4.0f },
    { "Rock & Metal",  "Primus",              -14.0f, 5.0f, 3.0f, 40.0f,  70.0f,  3.0f,  4.0f,  900.0f,  6.0f },
};
static constexpr int numFactoryPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout DBassAudioProcessor::createParameterLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&] (const char* id, const char* name, NormalisableRange<float> range, float def, const char* label)
    {
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { id, 1 }, name, range, def,
            AudioParameterFloatAttributes().withLabel (label)));
    };

    auto addBool = [&] (const char* id, const char* name)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, true));
    };

    addFloat (ParamIDs::inputGain,     "Input Gain",     { -24.0f, 24.0f, 0.1f },  0.0f, "dB");
    addFloat (ParamIDs::gateThreshold, "Gate Threshold", { -90.0f, -20.0f, 0.1f }, -60.0f, "dB");

    addBool  (ParamIDs::compOn, "Compressor On");
    addFloat (ParamIDs::compThreshold, "Comp Threshold", { -48.0f, 0.0f, 0.1f },   -20.0f, "dB");
    addFloat (ParamIDs::compRatio,     "Comp Ratio",     { 1.0f, 12.0f, 0.1f },    3.0f, ":1");
    addFloat (ParamIDs::compMakeup,    "Comp Makeup",    { 0.0f, 18.0f, 0.1f },    3.0f, "dB");

    addBool  (ParamIDs::driveOn, "Drive On");
    addFloat (ParamIDs::drive,         "Drive",          { 0.0f, 100.0f, 0.1f },   20.0f, "%");
    addFloat (ParamIDs::blend,         "Blend",          { 0.0f, 100.0f, 0.1f },   100.0f, "%");

    addBool  (ParamIDs::toneOn, "Tone On");
    addFloat (ParamIDs::bass,          "Bass",           { -15.0f, 15.0f, 0.1f },  0.0f, "dB");
    addFloat (ParamIDs::mid,           "Mid",            { -15.0f, 15.0f, 0.1f },  0.0f, "dB");
    addFloat (ParamIDs::midFreq,       "Mid Freq",       { 200.0f, 2000.0f, 1.0f, 0.5f }, 500.0f, "Hz");
    addFloat (ParamIDs::treble,        "Treble",         { -15.0f, 15.0f, 0.1f },  0.0f, "dB");

    addFloat (ParamIDs::master,        "Master",         { -40.0f, 6.0f, 0.1f },   -12.0f, "dB");

    return layout;
}

//==============================================================================
DBassAudioProcessor::DBassAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    pInputGain  = getParam (ParamIDs::inputGain);
    pGate       = getParam (ParamIDs::gateThreshold);
    pCompOn     = getParam (ParamIDs::compOn);
    pCompThresh = getParam (ParamIDs::compThreshold);
    pCompRatio  = getParam (ParamIDs::compRatio);
    pCompMakeup = getParam (ParamIDs::compMakeup);
    pDriveOn    = getParam (ParamIDs::driveOn);
    pDrive      = getParam (ParamIDs::drive);
    pBlend      = getParam (ParamIDs::blend);
    pToneOn     = getParam (ParamIDs::toneOn);
    pBass       = getParam (ParamIDs::bass);
    pMid        = getParam (ParamIDs::mid);
    pMidFreq    = getParam (ParamIDs::midFreq);
    pTreble     = getParam (ParamIDs::treble);
    pMaster     = getParam (ParamIDs::master);
}

DBassAudioProcessor::~DBassAudioProcessor() {}

//==============================================================================
const juce::String DBassAudioProcessor::getName() const { return JucePlugin_Name; }
bool DBassAudioProcessor::acceptsMidi() const  { return false; }
bool DBassAudioProcessor::producesMidi() const { return false; }
bool DBassAudioProcessor::isMidiEffect() const { return false; }
double DBassAudioProcessor::getTailLengthSeconds() const { return 0.0; }

//==============================================================================
// Programs (factory presets)
int DBassAudioProcessor::getNumPrograms()    { return numFactoryPresets; }
int DBassAudioProcessor::getCurrentProgram() { return currentProgram; }

void DBassAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= numFactoryPresets)
        return;

    currentProgram = index;
    applyFactoryPreset (factoryPresets[index]);
}

const juce::String DBassAudioProcessor::getProgramName (int index)
{
    if (index < 0 || index >= numFactoryPresets)
        return {};

    return factoryPresets[index].name;
}

juce::String DBassAudioProcessor::getProgramGroup (int index) const
{
    if (index < 0 || index >= numFactoryPresets)
        return {};

    return factoryPresets[index].group;
}

void DBassAudioProcessor::changeProgramName (int, const juce::String&) {}

void DBassAudioProcessor::setParamValue (const char* id, float value)
{
    if (auto* p = apvts.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void DBassAudioProcessor::applyFactoryPreset (const FactoryPreset& p)
{
    // Every preset starts with all modules switched on
    setParamValue (ParamIDs::compOn,  1.0f);
    setParamValue (ParamIDs::driveOn, 1.0f);
    setParamValue (ParamIDs::toneOn,  1.0f);

    setParamValue (ParamIDs::compThreshold, p.compThreshold);
    setParamValue (ParamIDs::compRatio,     p.compRatio);
    setParamValue (ParamIDs::compMakeup,    p.compMakeup);
    setParamValue (ParamIDs::drive,         p.drive);
    setParamValue (ParamIDs::blend,         p.blend);
    setParamValue (ParamIDs::bass,          p.bass);
    setParamValue (ParamIDs::mid,           p.mid);
    setParamValue (ParamIDs::midFreq,       p.midFreq);
    setParamValue (ParamIDs::treble,        p.treble);
}

//==============================================================================
// User presets
juce::File DBassAudioProcessor::getUserPresetDirectory()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
            .getChildFile ("DBass").getChildFile ("Presets");
}

bool DBassAudioProcessor::saveUserPreset (const juce::String& name)
{
    auto dir = getUserPresetDirectory();
    if (! dir.createDirectory())
        return false;

    auto file = dir.getChildFile (juce::File::createLegalFileName (name.trim()) + ".xml");
    std::unique_ptr<juce::XmlElement> xml (apvts.copyState().createXml());
    return xml != nullptr && xml->writeTo (file);
}

bool DBassAudioProcessor::loadUserPreset (const juce::File& file)
{
    std::unique_ptr<juce::XmlElement> xml (juce::XmlDocument::parse (file));
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType()))
        return false;

    apvts.replaceState (juce::ValueTree::fromXml (*xml));
    return true;
}

juce::Array<juce::File> DBassAudioProcessor::getUserPresetFiles() const
{
    return getUserPresetDirectory().findChildFiles (juce::File::findFiles, false, "*.xml");
}

//==============================================================================
void DBassAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // The DSP chain runs on ONE channel (bass is mono); the result is copied to all outputs.
    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 1 };

    inputGain.prepare (spec);
    inputGain.setRampDurationSeconds (0.02);
    compMakeupGain.prepare (spec);
    compMakeupGain.setRampDurationSeconds (0.02);
    masterGain.prepare (spec);
    masterGain.setRampDurationSeconds (0.02);

    gate.prepare (sampleRate);

    compressor.prepare (spec);
    compressor.setAttack (10.0f);
    compressor.setRelease (120.0f);

    limiter.prepare (spec);
    limiter.setThreshold (-1.0f);
    limiter.setRelease (50.0f);

    // 4x oversampling around the drive stage (cuts aliasing)
    oversampling.initProcessing ((size_t) samplesPerBlock);
    oversampling.reset();
    setLatencySamples (juce::roundToInt (oversampling.getLatencyInSamples()));

    preGainSmooth.reset (sampleRate * 4.0, 0.02);
    blendSmooth.reset (sampleRate, 0.02);
    preGainSmooth.setCurrentAndTargetValue (1.0f);
    blendSmooth.setCurrentAndTargetValue (pBlend->load() / 100.0f);

    dryBuffer.setSize (1, samplesPerBlock);

    using Coeffs = juce::dsp::IIR::Coefficients<float>;
    dcBlocker.prepare (spec);
    dcBlocker.coefficients = Coeffs::makeHighPass (sampleRate, 20.0f);
    lowShelf.prepare (spec);
    midPeak.prepare (spec);
    highShelf.prepare (spec);
    updateTone (true);
}

void DBassAudioProcessor::releaseResources() {}

bool DBassAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
     && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainOutputChannelSet() == layouts.getMainInputChannelSet();
}

//==============================================================================
void DBassAudioProcessor::updateTone (bool force)
{
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    const float b = pBass->load(), m = pMid->load(), f = pMidFreq->load(), t = pTreble->load();

    if (force || b != lastBass)
    {
        lowShelf.coefficients = Coeffs::makeLowShelf (currentSampleRate, 100.0f, 0.707f,
                                                      juce::Decibels::decibelsToGain (b));
        lastBass = b;
    }

    if (force || m != lastMid || f != lastMidFreq)
    {
        midPeak.coefficients = Coeffs::makePeakFilter (currentSampleRate, f, 0.8f,
                                                       juce::Decibels::decibelsToGain (m));
        lastMid = m;
        lastMidFreq = f;
    }

    if (force || t != lastTreble)
    {
        highShelf.coefficients = Coeffs::makeHighShelf (currentSampleRate, 3000.0f, 0.707f,
                                                        juce::Decibels::decibelsToGain (t));
        lastTreble = t;
    }
}

void DBassAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numOut     = getTotalNumOutputChannels();

    if (getTotalNumInputChannels() == 0 || numSamples == 0)
    {
        buffer.clear();
        return;
    }

    inputPeak.store (buffer.getMagnitude (0, 0, numSamples));

    // Update parameters from the knobs
    inputGain.setGainDecibels      (pInputGain->load());
    gate.setThresholdDb            (pGate->load());
    compressor.setThreshold        (pCompThresh->load());
    compressor.setRatio            (pCompRatio->load());
    compMakeupGain.setGainDecibels (pCompMakeup->load());
    masterGain.setGainDecibels     (pMaster->load());
    updateTone (false);

    const bool compOn  = pCompOn->load()  > 0.5f;
    const bool driveOn = pDriveOn->load() > 0.5f;
    const bool toneOn  = pToneOn->load()  > 0.5f;

    const float driveNorm = pDrive->load() / 100.0f;                 // 0..1
    preGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (driveNorm * 30.0f));
    blendSmooth.setTargetValue   (pBlend->load() / 100.0f);

    // Signal chain on channel 0 only (mono bass)
    float* mono = buffer.getWritePointer (0);
    juce::dsp::AudioBlock<float> block (&mono, 1, (size_t) numSamples);
    juce::dsp::ProcessContextReplacing<float> context (block);

    // 1. input gain + noise gate
    inputGain.process (context);
    gate.process (mono, numSamples);

    // 2. compressor
    if (compOn)
    {
        compressor.process (context);
        compMakeupGain.process (context);
    }

    // 3. wah goes here later

    // 4. preamp / drive (tube-style, oversampled) with clean blend
    if (driveOn)
    {
        if (dryBuffer.getNumSamples() < numSamples)
            dryBuffer.setSize (1, numSamples, false, false, true);
        juce::FloatVectorOperations::copy (dryBuffer.getWritePointer (0), mono, numSamples);

        auto osBlock = oversampling.processSamplesUp (block);
        float* d = osBlock.getChannelPointer (0);
        const int osN = (int) osBlock.getNumSamples();
        const float bias = 0.15f * driveNorm;                         // asymmetry = even harmonics
        const float biasOffset = std::tanh (bias);

        for (int i = 0; i < osN; ++i)
        {
            const float pre  = preGainSmooth.getNextValue();
            const float comp = 1.0f / std::sqrt (pre);                // rough level compensation
            d[i] = (std::tanh (d[i] * pre + bias) - biasOffset) * comp;
        }

        oversampling.processSamplesDown (block);
        dcBlocker.process (context);

        const float* dry = dryBuffer.getReadPointer (0);
        for (int i = 0; i < numSamples; ++i)
        {
            const float b = blendSmooth.getNextValue();
            mono[i] = dry[i] * (1.0f - b) + mono[i] * b;
        }
    }

    // 5. tone stack
    if (toneOn)
    {
        lowShelf.process (context);
        midPeak.process (context);
        highShelf.process (context);
    }

    // 6. cabinet IR and 7. reverb go here later

    // 8. master volume + limiter
    masterGain.process (context);
    limiter.process (context);

    outputPeak.store  (buffer.getMagnitude (0, 0, numSamples));
    outputLevel.store (buffer.getRMSLevel (0, 0, numSamples));

    // Copy the mono result to every other output channel
    for (int ch = 1; ch < numOut; ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);
}

//==============================================================================
bool DBassAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* DBassAudioProcessor::createEditor()
{
    return new DBassAudioProcessorEditor (*this);
}

//==============================================================================
void DBassAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    std::unique_ptr<juce::XmlElement> xml (apvts.copyState().createXml());
    copyXmlToBinary (*xml, destData);
}

void DBassAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DBassAudioProcessor();
}
