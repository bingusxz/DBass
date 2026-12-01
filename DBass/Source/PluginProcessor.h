#pragma once

#include <JuceHeader.h>

//==============================================================================
namespace ParamIDs
{
    inline constexpr const char* inputGain     = "inputGain";
    inline constexpr const char* gateThreshold = "gateThreshold";
    inline constexpr const char* compOn        = "compOn";
    inline constexpr const char* compThreshold = "compThreshold";
    inline constexpr const char* compRatio     = "compRatio";
    inline constexpr const char* compMakeup    = "compMakeup";
    inline constexpr const char* driveOn       = "driveOn";
    inline constexpr const char* drive         = "drive";
    inline constexpr const char* blend         = "blend";
    inline constexpr const char* toneOn        = "toneOn";
    inline constexpr const char* bass          = "bass";
    inline constexpr const char* mid           = "mid";
    inline constexpr const char* midFreq       = "midFreq";
    inline constexpr const char* treble        = "treble";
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
    float drive, blend;
    float bass, mid, midFreq, treble;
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

    std::atomic<float>* getParam (const char* id) { return apvts.getRawParameterValue (id); }

    // Parameter pointers (cached)
    std::atomic<float> *pInputGain, *pGate,
                       *pCompOn, *pCompThresh, *pCompRatio, *pCompMakeup,
                       *pDriveOn, *pDrive, *pBlend,
                       *pToneOn, *pBass, *pMid, *pMidFreq, *pTreble,
                       *pMaster;

    // DSP
    double currentSampleRate = 44100.0;
    int currentProgram = 0;

    juce::dsp::Gain<float>       inputGain, compMakeupGain, masterGain;
    SimpleGate                   gate;
    juce::dsp::Compressor<float> compressor;
    juce::dsp::Limiter<float>    limiter;

    juce::dsp::Oversampling<float> oversampling { 1, 2,
        juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::SmoothedValue<float> preGainSmooth, blendSmooth;
    juce::AudioBuffer<float>   dryBuffer;

    using Filter = juce::dsp::IIR::Filter<float>;
    Filter dcBlocker, lowShelf, midPeak, highShelf;
    float lastBass = 1000.0f, lastMid = 1000.0f, lastMidFreq = 0.0f, lastTreble = 1000.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DBassAudioProcessor)
};
