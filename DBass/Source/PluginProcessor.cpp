#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Factory presets. These are TONE APPROXIMATIONS of each player's classic sound,
// not captures of the real rigs. Everything is tweakable.
// Input gain, gate and master are left alone by presets.
// cabType: 0 = Classic 8x10, 1 = Punch 4x10, 2 = Vintage 1x15, 3 = Modern 2x12, 4 = Custom IR
static const FactoryPreset factoryPresets[] =
{
    //                                comp                  wah                     drive        tone                           cab                 reverb
    //  group            name         thr   rat  mk         on  pos  auto res       drv  blend   bass  mid  midHz  treb      type low  high      mix size damp
    { "Classic Rock", "Money for Nothing", -20, 3.0f, 3,    0, 50,  0, 3.5f,       35,  80,       2,  6,  800,  2,         1, 40, 7000,       0, 30, 50 },
    { "Classic Rock", "Early Beatles",     -24, 2.5f, 2,    0, 50,  0, 3.5f,       10, 100,       4,  1,  350, -6,         2, 40, 4500,      10, 25, 60 },
    { "Classic Rock", "Later Beatles",     -20, 3.0f, 3,    0, 50,  0, 3.5f,       25,  90,       1,  5,  900,  1,         1, 40, 6500,       8, 25, 55 },
    { "Classic Rock", "Eagles",            -26, 2.5f, 3,    0, 50,  0, 3.5f,        0, 100,       2,  0,  500, -2,         0, 40, 6000,      14, 35, 55 },
    { "Classic Rock", "Led Zeppelin",      -22, 3.5f, 3,    0, 50,  0, 3.5f,       22,  90,       3,  3,  600,  1,         0, 40, 6500,       6, 25, 50 },
    { "Classic Rock", "Queen",             -20, 3.0f, 3,    0, 50,  0, 3.5f,       18,  95,       2,  4, 1000,  3,         3, 45, 8000,       8, 30, 45 },
    { "Classic Rock", "The Who",           -16, 4.0f, 3,    0, 50,  0, 3.5f,       55,  65,       0,  5, 1500,  7,         3, 50, 9000,       0, 25, 50 },
    { "Classic Rock", "Pink Floyd",        -24, 3.0f, 3,    0, 50,  0, 3.5f,       15,  95,       3,  2,  500, -2,         0, 40, 5500,      22, 55, 60 },
    { "Classic Rock", "Fleetwood Mac",     -26, 2.5f, 3,    0, 50,  0, 3.5f,        5, 100,       4, -1,  400, -3,         2, 40, 5000,      10, 30, 60 },
    { "Classic Rock", "The Police",        -20, 3.5f, 3,    0, 50,  0, 3.5f,       12, 100,       2,  2,  700,  3,         1, 45, 7500,      12, 28, 50 },

    { "Soul & Funk",  "Motown",            -22, 4.0f, 4,    0, 50,  0, 3.5f,        5, 100,       5, -2,  400, -8,         2, 40, 3800,       6, 20, 70 },
    { "Soul & Funk",  "Stax Soul",         -22, 3.5f, 3,    0, 50,  0, 3.5f,        8, 100,       4,  1,  500, -4,         2, 40, 4500,       8, 22, 65 },
    { "Soul & Funk",  "Clean Slap",        -16, 4.0f, 3,    0, 50,  0, 3.5f,        0, 100,       4, -8,  500,  7,         3, 40, 9000,       4, 20, 50 },
    { "Soul & Funk",  "Chili Peppers",     -14, 5.0f, 3,    0, 50,  0, 3.5f,       30,  75,       3, -3,  600,  6,         1, 45, 8000,       0, 20, 50 },
    { "Soul & Funk",  "Disco Funk",        -20, 4.0f, 3,    0, 50,  0, 3.5f,        0, 100,       3, -4,  450,  5,         1, 40, 8500,      10, 30, 45 },

    { "Rock & Metal", "Rock Grit",         -18, 4.0f, 3,    0, 50,  0, 3.5f,       60,  70,       3,  3,  700,  3,         0, 40, 6500,       0, 25, 50 },
    { "Rock & Metal", "Metallica",         -16, 5.0f, 3,    1, 40, 55, 4.5f,       85,  60,       0,  4, 1000,  5,         3, 50, 8500,       0, 25, 50 },
    { "Rock & Metal", "Black Sabbath",     -18, 3.0f, 3,    0, 50,  0, 3.5f,       50,  80,       5,  2,  450,  0,         0, 35, 5500,       5, 30, 55 },
    { "Rock & Metal", "Iron Maiden",       -14, 5.0f, 3,    0, 50,  0, 3.5f,       45,  70,       1,  5, 1200,  6,         3, 50, 9000,       0, 25, 50 },
    { "Rock & Metal", "Rush",              -18, 4.0f, 3,    0, 50,  0, 3.5f,       30,  70,       2,  3,  800,  5,         3, 45, 8500,       6, 28, 50 },
    { "Rock & Metal", "Rage Against",      -16, 5.0f, 3,    0, 50,  0, 3.5f,       75,  65,       3,  1,  500,  4,         0, 45, 7000,       0, 25, 50 },
    { "Rock & Metal", "Primus",            -14, 5.0f, 3,    0, 50,  0, 3.5f,       40,  70,       3,  4,  900,  6,         1, 45, 8500,       4, 20, 50 },
};
static constexpr int numFactoryPresets = (int) (sizeof (factoryPresets) / sizeof (factoryPresets[0]));

//==============================================================================
// Built-in cabinet voicings: highpass, two peaks, lowpass.
struct CabVoice { float hp, f1, g1, q1, f2, g2, q2, lp; };

static const CabVoice cabVoices[4] =
{
    { 40.0f, 100.0f,  3.0f, 0.9f,  700.0f, -2.0f, 1.0f, 4500.0f },   // Classic 8x10
    { 50.0f, 120.0f,  1.0f, 1.0f, 1800.0f,  3.0f, 1.0f, 6000.0f },   // Punch 4x10
    { 45.0f,  80.0f,  4.0f, 1.0f, 2500.0f, -4.0f, 0.8f, 3500.0f },   // Vintage 1x15
    { 55.0f, 150.0f,  2.0f, 1.0f, 3500.0f,  3.0f, 1.2f, 8000.0f },   // Modern 2x12
};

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

    auto addBool = [&] (const char* id, const char* name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };

    addFloat (ParamIDs::inputGain,     "Input Gain",     { -24.0f, 24.0f, 0.1f },  0.0f, "dB");
    addFloat (ParamIDs::gateThreshold, "Gate Threshold", { -90.0f, -20.0f, 0.1f }, -60.0f, "dB");

    addBool  (ParamIDs::compOn, "Compressor On", true);
    addFloat (ParamIDs::compThreshold, "Comp Threshold", { -48.0f, 0.0f, 0.1f },   -20.0f, "dB");
    addFloat (ParamIDs::compRatio,     "Comp Ratio",     { 1.0f, 12.0f, 0.1f },    3.0f, ":1");
    addFloat (ParamIDs::compMakeup,    "Comp Makeup",    { 0.0f, 18.0f, 0.1f },    3.0f, "dB");

    addBool  (ParamIDs::wahOn, "Wah On", false);
    addFloat (ParamIDs::wahPos,        "Wah Position",   { 0.0f, 100.0f, 0.1f },   50.0f, "%");
    addFloat (ParamIDs::wahAuto,       "Wah Auto",       { 0.0f, 100.0f, 0.1f },   0.0f, "%");
    addFloat (ParamIDs::wahRes,        "Wah Resonance",  { 1.0f, 8.0f, 0.1f },     3.5f, "");

    addBool  (ParamIDs::driveOn, "Drive On", true);
    addFloat (ParamIDs::drive,         "Drive",          { 0.0f, 100.0f, 0.1f },   20.0f, "%");
    addFloat (ParamIDs::blend,         "Blend",          { 0.0f, 100.0f, 0.1f },   100.0f, "%");

    addBool  (ParamIDs::toneOn, "Tone On", true);
    addFloat (ParamIDs::bass,          "Bass",           { -15.0f, 15.0f, 0.1f },  0.0f, "dB");
    addFloat (ParamIDs::mid,           "Mid",            { -15.0f, 15.0f, 0.1f },  0.0f, "dB");
    addFloat (ParamIDs::midFreq,       "Mid Freq",       { 200.0f, 2000.0f, 1.0f, 0.5f }, 500.0f, "Hz");
    addFloat (ParamIDs::treble,        "Treble",         { -15.0f, 15.0f, 0.1f },  0.0f, "dB");

    addBool  (ParamIDs::cabOn, "Cabinet On", true);
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::cabType, 1 }, "Cabinet",
        StringArray { "Classic 8x10", "Punch 4x10", "Vintage 1x15", "Modern 2x12", "Custom IR" }, 0));
    addFloat (ParamIDs::cabLowCut,     "Cab Low Cut",    { 20.0f, 200.0f, 1.0f },  40.0f, "Hz");
    addFloat (ParamIDs::cabHighCut,    "Cab High Cut",   { 2000.0f, 12000.0f, 10.0f }, 7000.0f, "Hz");

    addBool  (ParamIDs::reverbOn, "Reverb On", true);
    addFloat (ParamIDs::reverbSize,    "Reverb Size",    { 0.0f, 100.0f, 0.1f },   30.0f, "%");
    addFloat (ParamIDs::reverbDamp,    "Reverb Damping", { 0.0f, 100.0f, 0.1f },   50.0f, "%");
    addFloat (ParamIDs::reverbMix,     "Reverb Mix",     { 0.0f, 100.0f, 0.1f },   0.0f, "%");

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
    pWahOn      = getParam (ParamIDs::wahOn);
    pWahPos     = getParam (ParamIDs::wahPos);
    pWahAuto    = getParam (ParamIDs::wahAuto);
    pWahRes     = getParam (ParamIDs::wahRes);
    pDriveOn    = getParam (ParamIDs::driveOn);
    pDrive      = getParam (ParamIDs::drive);
    pBlend      = getParam (ParamIDs::blend);
    pToneOn     = getParam (ParamIDs::toneOn);
    pBass       = getParam (ParamIDs::bass);
    pMid        = getParam (ParamIDs::mid);
    pMidFreq    = getParam (ParamIDs::midFreq);
    pTreble     = getParam (ParamIDs::treble);
    pCabOn      = getParam (ParamIDs::cabOn);
    pCabType    = getParam (ParamIDs::cabType);
    pCabLow     = getParam (ParamIDs::cabLowCut);
    pCabHigh    = getParam (ParamIDs::cabHighCut);
    pReverbOn   = getParam (ParamIDs::reverbOn);
    pReverbSize = getParam (ParamIDs::reverbSize);
    pReverbDamp = getParam (ParamIDs::reverbDamp);
    pReverbMix  = getParam (ParamIDs::reverbMix);
    pMaster     = getParam (ParamIDs::master);

    for (auto& s : tunerRing)
        s.store (0.0f);
}

DBassAudioProcessor::~DBassAudioProcessor() {}

//==============================================================================
const juce::String DBassAudioProcessor::getName() const { return JucePlugin_Name; }
bool DBassAudioProcessor::acceptsMidi() const  { return false; }
bool DBassAudioProcessor::producesMidi() const { return false; }
bool DBassAudioProcessor::isMidiEffect() const { return false; }
double DBassAudioProcessor::getTailLengthSeconds() const { return 3.0; }   // reverb tail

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
    // Every preset starts with these modules switched on
    setParamValue (ParamIDs::compOn,   1.0f);
    setParamValue (ParamIDs::driveOn,  1.0f);
    setParamValue (ParamIDs::toneOn,   1.0f);
    setParamValue (ParamIDs::cabOn,    1.0f);
    setParamValue (ParamIDs::reverbOn, 1.0f);

    setParamValue (ParamIDs::compThreshold, p.compThreshold);
    setParamValue (ParamIDs::compRatio,     p.compRatio);
    setParamValue (ParamIDs::compMakeup,    p.compMakeup);

    setParamValue (ParamIDs::wahOn,   p.wahOn);
    setParamValue (ParamIDs::wahPos,  p.wahPos);
    setParamValue (ParamIDs::wahAuto, p.wahAuto);
    setParamValue (ParamIDs::wahRes,  p.wahRes);

    setParamValue (ParamIDs::drive,   p.drive);
    setParamValue (ParamIDs::blend,   p.blend);

    setParamValue (ParamIDs::bass,    p.bass);
    setParamValue (ParamIDs::mid,     p.mid);
    setParamValue (ParamIDs::midFreq, p.midFreq);
    setParamValue (ParamIDs::treble,  p.treble);

    setParamValue (ParamIDs::cabType,     p.cabType);
    setParamValue (ParamIDs::cabLowCut,   p.cabLowCut);
    setParamValue (ParamIDs::cabHighCut,  p.cabHighCut);

    setParamValue (ParamIDs::reverbMix,   p.reverbMix);
    setParamValue (ParamIDs::reverbSize,  p.reverbSize);
    setParamValue (ParamIDs::reverbDamp,  p.reverbDamp);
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
    restoreIRFromState();
    return true;
}

juce::Array<juce::File> DBassAudioProcessor::getUserPresetFiles() const
{
    return getUserPresetDirectory().findChildFiles (juce::File::findFiles, false, "*.xml");
}

//==============================================================================
// Cabinet IR
void DBassAudioProcessor::loadIR (const juce::File& file)
{
    if (! file.existsAsFile())
        return;

    convolution.loadImpulseResponse (file, juce::dsp::Convolution::Stereo::no,
                                     juce::dsp::Convolution::Trim::yes, (size_t) 0,
                                     juce::dsp::Convolution::Normalise::yes);
    irLoaded = true;
    apvts.state.setProperty ("irPath", file.getFullPathName(), nullptr);

    setParamValue (ParamIDs::cabOn,   1.0f);
    setParamValue (ParamIDs::cabType, 4.0f);   // Custom IR
}

juce::String DBassAudioProcessor::getIRName() const
{
    const auto path = apvts.state.getProperty ("irPath").toString();
    return path.isEmpty() ? juce::String ("No IR loaded") : juce::File (path).getFileName();
}

void DBassAudioProcessor::restoreIRFromState()
{
    const auto path = apvts.state.getProperty ("irPath").toString();
    juce::File f (path);

    if (path.isNotEmpty() && f.existsAsFile())
    {
        convolution.loadImpulseResponse (f, juce::dsp::Convolution::Stereo::no,
                                         juce::dsp::Convolution::Trim::yes, (size_t) 0,
                                         juce::dsp::Convolution::Normalise::yes);
        irLoaded = true;
    }
}

//==============================================================================
// Tuner
void DBassAudioProcessor::feedTuner (const float* data, int numSamples)
{
    int w = tunerWrite.load (std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        tunerAcc += data[i];
        if (++tunerCount == 4)
        {
            tunerRing[(size_t) w].store (tunerAcc * 0.25f, std::memory_order_relaxed);
            w = (w + 1) & (tunerRingSize - 1);
            tunerAcc = 0.0f;
            tunerCount = 0;
        }
    }

    tunerWrite.store (w, std::memory_order_release);
}

bool DBassAudioProcessor::getTunerSamples (float* dest, int numSamples) const
{
    if (numSamples > tunerRingSize)
        return false;

    const int end = tunerWrite.load (std::memory_order_acquire);
    for (int k = 0; k < numSamples; ++k)
        dest[k] = tunerRing[(size_t) ((end - numSamples + k + tunerRingSize) & (tunerRingSize - 1))]
                      .load (std::memory_order_relaxed);
    return true;
}

//==============================================================================
void DBassAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // The main DSP chain runs on ONE channel (bass is mono); the result is copied to all outputs.
    juce::dsp::ProcessSpec spec  { sampleRate, (juce::uint32) samplesPerBlock, 1 };
    juce::dsp::ProcessSpec spec2 { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    inputGain.prepare (spec);
    inputGain.setRampDurationSeconds (0.02);
    compMakeupGain.prepare (spec);
    compMakeupGain.setRampDurationSeconds (0.02);
    masterGain.prepare (spec2);
    masterGain.setRampDurationSeconds (0.02);

    gate.prepare (sampleRate);

    compressor.prepare (spec);
    compressor.setAttack (10.0f);
    compressor.setRelease (120.0f);

    limiter.prepare (spec2);
    limiter.setThreshold (-1.0f);
    limiter.setRelease (50.0f);

    // wah: resonant lowpass swept by position and/or the playing dynamics
    wahFilter.prepare (spec);
    wahFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    wahPosSmooth.reset (sampleRate, 0.03);
    wahPosSmooth.setCurrentAndTargetValue (pWahPos->load() / 100.0f);
    wahAtk = 1.0f - std::exp (-1.0f / (0.005f * (float) sampleRate));
    wahRel = 1.0f - std::exp (-1.0f / (0.120f * (float) sampleRate));
    wahEnv = 0.0f;

    // 4x oversampling around the drive stage (cuts aliasing)
    oversampling.initProcessing ((size_t) samplesPerBlock);
    oversampling.reset();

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

    cabHp.prepare (spec);
    cabPeak1.prepare (spec);
    cabPeak2.prepare (spec);
    cabLp.prepare (spec);
    userHp.prepare (spec);
    userLp.prepare (spec);
    convolution.prepare (spec);
    updateCab (true);
    restoreIRFromState();

    reverb.setSampleRate (sampleRate);
    reverb.reset();

    practice.prepare (sampleRate);
    demo.prepare (sampleRate);
    demo.setGain (0.55f);      // roughly the level of a bass guitar signal

    setLatencySamples (juce::roundToInt (oversampling.getLatencyInSamples()) + convolution.getLatency());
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

void DBassAudioProcessor::updateCab (bool force)
{
    using Coeffs = juce::dsp::IIR::Coefficients<float>;

    const int type = juce::jlimit (0, 4, (int) pCabType->load());

    if ((force || type != lastCabType) && type < 4)
    {
        const auto& v = cabVoices[type];
        cabHp.coefficients    = Coeffs::makeHighPass (currentSampleRate, v.hp);
        cabPeak1.coefficients = Coeffs::makePeakFilter (currentSampleRate, v.f1, v.q1, juce::Decibels::decibelsToGain (v.g1));
        cabPeak2.coefficients = Coeffs::makePeakFilter (currentSampleRate, v.f2, v.q2, juce::Decibels::decibelsToGain (v.g2));
        cabLp.coefficients    = Coeffs::makeLowPass (currentSampleRate, v.lp);
    }
    lastCabType = type;

    const float low = pCabLow->load(), high = pCabHigh->load();

    if (force || low != lastCabLow)
    {
        userHp.coefficients = Coeffs::makeHighPass (currentSampleRate, low);
        lastCabLow = low;
    }

    if (force || high != lastCabHigh)
    {
        userLp.coefficients = Coeffs::makeLowPass (currentSampleRate, high);
        lastCabHigh = high;
    }
}

void DBassAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numOut     = getTotalNumOutputChannels();

    if (numSamples == 0 || numOut == 0)
    {
        buffer.clear();
        return;
    }

    // No input device (e.g. the audio interface isn't connected): run on silence so that
    // the LEARN tab sounds and the tuner/meters still work.
    if (getTotalNumInputChannels() == 0)
        buffer.clear();

    // preset preview riff is mixed into the input, so it goes through the whole chain
    demo.process (buffer.getWritePointer (0), nullptr, numSamples);

    inputPeak.store (buffer.getMagnitude (0, 0, numSamples));

    if (tunerActive.load())
        feedTuner (buffer.getReadPointer (0), numSamples);

    // Update parameters from the knobs
    inputGain.setGainDecibels      (pInputGain->load());
    gate.setThresholdDb            (pGate->load());
    compressor.setThreshold        (pCompThresh->load());
    compressor.setRatio            (pCompRatio->load());
    compMakeupGain.setGainDecibels (pCompMakeup->load());
    masterGain.setGainDecibels     (pMaster->load());
    updateTone (false);
    updateCab (false);

    const bool compOn  = pCompOn->load()  > 0.5f;
    const bool wahOn   = pWahOn->load()   > 0.5f;
    const bool driveOn = pDriveOn->load() > 0.5f;
    const bool toneOn  = pToneOn->load()  > 0.5f;
    const bool cabOn   = pCabOn->load()   > 0.5f;

    const float driveNorm = pDrive->load() / 100.0f;                 // 0..1
    preGainSmooth.setTargetValue (juce::Decibels::decibelsToGain (driveNorm * 30.0f));
    blendSmooth.setTargetValue   (pBlend->load() / 100.0f);
    wahPosSmooth.setTargetValue  (pWahPos->load() / 100.0f);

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

    // 3. wah (manual position + optional envelope "auto" sweep)
    if (wahOn)
    {
        const float autoAmount = pWahAuto->load() / 100.0f;
        wahFilter.setResonance (pWahRes->load());

        for (int i = 0; i < numSamples; ++i)
        {
            const float x = mono[i];
            const float a = std::abs (x);
            wahEnv += (a - wahEnv) * (a > wahEnv ? wahAtk : wahRel);

            const float sweep = juce::jlimit (0.0f, 1.0f,
                                    wahPosSmooth.getNextValue()
                                    + autoAmount * juce::jlimit (0.0f, 1.0f, wahEnv * 3.0f));

            wahFilter.setCutoffFrequency (250.0f * std::pow (10.0f, sweep));   // 250 Hz .. 2.5 kHz
            mono[i] = 0.75f * wahFilter.processSample (0, x) + 0.25f * x;
        }
    }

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

    // 6. cabinet: built-in voicing or your own IR, plus low/high cut
    if (cabOn)
    {
        const int cabType = juce::jlimit (0, 4, (int) pCabType->load());

        if (cabType < 4)
        {
            cabHp.process (context);
            cabPeak1.process (context);
            cabPeak2.process (context);
            cabLp.process (context);
        }
        else if (irLoaded.load())
        {
            convolution.process (context);
        }

        userHp.process (context);
        userLp.process (context);
    }

    // Copy the mono result to every other output channel
    for (int ch = 1; ch < numOut; ++ch)
        buffer.copyFrom (ch, 0, buffer, 0, 0, numSamples);

    // 7. reverb (stereo)
    const float mix = pReverbMix->load() / 100.0f;
    if (pReverbOn->load() > 0.5f && mix > 0.001f)
    {
        juce::Reverb::Parameters rp;
        rp.roomSize   = pReverbSize->load() / 100.0f;
        rp.damping    = pReverbDamp->load() / 100.0f;
        rp.wetLevel   = mix * 0.4f;
        rp.dryLevel   = 1.0f - 0.5f * mix;
        rp.width      = 1.0f;
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);

        if (numOut >= 2)
            reverb.processStereo (buffer.getWritePointer (0), buffer.getWritePointer (1), numSamples);
        else
            reverb.processMono (buffer.getWritePointer (0), numSamples);
    }

    // 8. master volume + limiter on all output channels
    {
        juce::dsp::AudioBlock<float> outBlock (buffer.getArrayOfWritePointers(), (size_t) numOut, (size_t) numSamples);
        juce::dsp::ProcessContextReplacing<float> outContext (outBlock);
        masterGain.process (outContext);
        limiter.process (outContext);
    }

    // practice sounds from the LEARN tab: added after the master so the amp's master knob
    // doesn't make them inaudible (the tuner still mutes everything below)
    practice.process (buffer.getWritePointer (0), numOut >= 2 ? buffer.getWritePointer (1) : nullptr, numSamples);

    outputPeak.store  (buffer.getMagnitude (0, 0, numSamples));
    outputLevel.store (buffer.getRMSLevel (0, 0, numSamples));

    // The tuner mutes the output so you can tune silently
    if (tunerActive.load())
        buffer.clear();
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
    {
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
        restoreIRFromState();
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DBassAudioProcessor();
}
