#pragma once

#include <JuceHeader.h>
#include <array>
#include "PracticeSynth.h"

//==============================================================================
namespace ParamIDs
{
    inline constexpr const char* inputGain     = "inputGain";
    inline constexpr const char* gateThreshold = "gateThreshold";

    inline constexpr const char* compOn        = "compOn";
    inline constexpr const char* compThreshold = "compThreshold";
    inline constexpr const char* compRatio     = "compRatio";
    inline constexpr const char* compMakeup    = "compMakeup";

    inline constexpr const char* wahOn         = "wahOn";
    inline constexpr const char* wahPos        = "wahPos";
    inline constexpr const char* wahAuto       = "wahAuto";
    inline constexpr const char* wahRes        = "wahRes";

    inline constexpr const char* driveOn       = "driveOn";
    inline constexpr const char* drive         = "drive";
    inline constexpr const char* blend         = "blend";

    inline constexpr const char* toneOn        = "toneOn";
    inline constexpr const char* bass          = "bass";
    inline constexpr const char* mid           = "mid";
    inline constexpr const char* midFreq       = "midFreq";
    inline constexpr const char* treble        = "treble";

    inline constexpr const char* cabOn         = "cabOn";
    inline constexpr const char* cabType       = "cabType";
    inline constexpr const char* cabLowCut     = "cabLowCut";
    inline constexpr const char* cabHighCut    = "cabHighCut";

    inline constexpr const char* reverbOn      = "reverbOn";
    inline constexpr const char* reverbSize    = "reverbSize";
    inline constexpr const char* reverbDamp    = "reverbDamp";
    inline constexpr const char* reverbMix     = "reverbMix";

    inline constexpr const char* master        = "master";
}

//==============================================================================
// Simple noise gate: peak detector with decay, hysteresis and smoothed gain.
class SimpleGate
{
public:
    void prepare (double sampleRate)
    {
        attackCoef  = std::exp (-1.0f / (0.001f * (float) sampleRate));   // 1 ms open
        releaseCoef = std::exp (-1.0f / (0.080f * (float) sampleRate));   // 80 ms close
        decayCoef   = std::exp (-1.0f / (0.050f * (float) sampleRate));   // 50 ms detector decay
        reset();
    }

    void reset() { env = 0.0f; gain = 0.0f; open = false; }

    void setThresholdDb (float db) { threshold = juce::Decibels::decibelsToGain (db); }

    void process (float* data, int numSamples)
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float x = std::abs (data[i]);
            env = std::max (x, env * decayCoef);

            if (! open && env > threshold)            open = true;
            else if (open && env < threshold * 0.7f)  open = false;

            const float target = open ? 1.0f : 0.0f;
            const float coef   = open ? attackCoef : releaseCoef;
            gain = target + coef * (gain - target);

            data[i] *= gain;
        }
    }

private:
    float attackCoef = 0.0f, releaseCoef = 0.0f, decayCoef = 0.0f;
    float env = 0.0f, gain = 0.0f, threshold = 0.001f;
    bool open = false;
};

//==============================================================================
struct FactoryPreset
{
    const char* group;
    const char* name;
    float compThreshold, compRatio, compMakeup;
    float wahOn, wahPos, wahAuto, wahRes;
    float drive, blend;
    float bass, mid, midFreq, treble;
    float cabType, cabLowCut, cabHighCut;
    float reverbMix, reverbSize, reverbDamp;
};

//==============================================================================
class DBassAudioProcessor  : public juce::AudioProcessor
{
public:
    DBassAudioProcessor();
    ~DBassAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    // Programs = the factory presets
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;
    juce::String getProgramGroup (int index) const;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    // User presets (saved as .xml files in Documents\DBass\Presets)
    static juce::File getUserPresetDirectory();
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& file);
    juce::Array<juce::File> getUserPresetFiles() const;

    //==============================================================================
    // Cabinet impulse response (your own .wav IR files)
    void loadIR (const juce::File& file);
    juce::String getIRName() const;

    // Tuner: the audio thread keeps a small decimated copy of the raw input
    bool getTunerSamples (float* dest, int numSamples) const;
    std::atomic<bool> tunerActive { false };

    // LEARN tab: play notes / sequences through the output
    void playPractice (const std::vector<int>& midiNotes, float bpm) { practice.play (midiNotes, bpm); }
    void stopPractice() { practice.stop(); }
    // Preset preview: a short built-in bass riff fed into the START of the amp chain,
    // so you hear what the current settings do (there is no bass plugged in to test with).
    void playDemo()
    {
        static const std::vector<int> riff { 28, 28, 31, 28, 33, 28, 35, 33,
                                             28, 28, 31, 28, 33, 31, 30, 28 };   // E minor pentatonic groove
        demo.play (riff, 210.0f);
    }
    void stopDemo() { demo.stop(); }

    bool isPracticePlaying() const { return practice.isPlaying(); }
    int  getPracticeNote() const   { return practice.currentNote(); }

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;

    // Levels for the meters, written by the audio thread
    std::atomic<float> inputPeak   { 0.0f };
    std::atomic<float> outputPeak  { 0.0f };
    std::atomic<float> outputLevel { 0.0f };   // RMS, drives the VU needle

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void applyFactoryPreset (const FactoryPreset& p);
    void setParamValue (const char* id, float value);
    void updateTone (bool force);
    void updateCab (bool force);
    void restoreIRFromState();
    void feedTuner (const float* data, int numSamples);

    std::atomic<float>* getParam (const char* id) { return apvts.getRawParameterValue (id); }

    // Parameter pointers (cached)
    std::atomic<float> *pInputGain, *pGate,
                       *pCompOn, *pCompThresh, *pCompRatio, *pCompMakeup,
                       *pWahOn, *pWahPos, *pWahAuto, *pWahRes,
                       *pDriveOn, *pDrive, *pBlend,
                       *pToneOn, *pBass, *pMid, *pMidFreq, *pTreble,
                       *pCabOn, *pCabType, *pCabLow, *pCabHigh,
                       *pReverbOn, *pReverbSize, *pReverbDamp, *pReverbMix,
                       *pMaster;

    // DSP
    double currentSampleRate = 44100.0;
    int currentProgram = 0;

    juce::dsp::Gain<float>       inputGain, compMakeupGain, masterGain;
    SimpleGate                   gate;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::Limiter<float>    limiter;

    // wah
    juce::dsp::StateVariableTPTFilter<float> wahFilter;
    juce::SmoothedValue<float> wahPosSmooth;
    float wahEnv = 0.0f, wahAtk = 0.01f, wahRel = 0.001f;

    // drive
    juce::dsp::Oversampling<float> oversampling { 1, 2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::SmoothedValue<float> preGainSmooth, blendSmooth;
    juce::AudioBuffer<float>   dryBuffer;

    using Filter = juce::dsp::IIR::Filter<float>;
    Filter dcBlocker, lowShelf, midPeak, highShelf;
    float lastBass = 1000.0f, lastMid = 1000.0f, lastMidFreq = 0.0f, lastTreble = 1000.0f;

    // cabinet
    Filter cabHp, cabPeak1, cabPeak2, cabLp, userHp, userLp;
    juce::dsp::Convolution convolution;
    std::atomic<bool> irLoaded { false };
    int lastCabType = -1;
    float lastCabLow = -1.0f, lastCabHigh = -1.0f;

    // reverb
    juce::Reverb reverb;

    // practice sounds for the LEARN tab
    PracticeSynth practice;
    PracticeSynth demo;       // preset preview riff, goes through the whole amp

    // tuner ring buffer (input decimated by 4)
    static constexpr int tunerRingSize = 2048;
    std::array<std::atomic<float>, tunerRingSize> tunerRing;
    std::atomic<int> tunerWrite { 0 };
    float tunerAcc = 0.0f;
    int tunerCount = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DBassAudioProcessor)
};
