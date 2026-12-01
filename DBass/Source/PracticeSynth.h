#pragma once

#include <JuceHeader.h>
#include <vector>

//==============================================================================
// Tiny bass-ish synth used by the LEARN tab to play scales, arpeggios and single notes.
// play()/stop() are called from the UI thread, process() from the audio thread.
class PracticeSynth
{
public:
    void prepare (double sr) { sampleRate = sr; }
    void setGain (float g)   { gain = g; }

    void play (const std::vector<int>& midiNotes, float bpm)
    {
        const juce::SpinLock::ScopedLockType l (lock);
        pending = midiNotes;
        pendingBpm = bpm;
        hasPending = true;
    }

    void stop()
    {
        const juce::SpinLock::ScopedLockType l (lock);
        pending.clear();
        hasPending = true;
    }

    // For the UI: is a sequence sounding right now, and which MIDI note is it on?
    bool isPlaying() const   { return playingFlag.load(); }
    int  currentNote() const { return currentMidiNote.load(); }

    // Adds the synth output on top of what is already in left/right (right may be null).
    void process (float* left, float* right, int numSamples)
    {
        {
            const juce::SpinLock::ScopedTryLockType l (lock);
            if (l.isLocked() && hasPending)
            {
                sequence = pending;
                noteSeconds = 60.0f / juce::jmax (20.0f, pendingBpm);
                hasPending = false;
                index = -1;
                samplesLeft = 0;
                active = ! sequence.empty();
                playingFlag.store (active);
                if (! active)
                    currentMidiNote.store (-1);
            }
        }

        if (! active)
            return;

        const float dt = 1.0f / (float) sampleRate;
        const float twoPi = juce::MathConstants<float>::twoPi;

        for (int i = 0; i < numSamples; ++i)
        {
            if (samplesLeft <= 0)
            {
                if (++index >= (int) sequence.size())
                {
                    active = false;
                    playingFlag.store (false);
                    currentMidiNote.store (-1);
                    break;
                }

                currentMidiNote.store (sequence[(size_t) index]);
                freq = 440.0f * std::pow (2.0f, ((float) sequence[(size_t) index] - 69.0f) / 12.0f);
                samplesLeft = juce::jmax (1, (int) (noteSeconds * (float) sampleRate));
                t = 0.0f;
            }

            const float attack = juce::jmin (1.0f, t / 0.004f);
            const float fade   = juce::jmin (1.0f, (float) samplesLeft / (0.03f * (float) sampleRate));
            const float env    = attack * fade * std::exp (-t * 2.5f);

            // plucked-bass tone: strong upper harmonics so it's audible on small speakers too
            // (the fundamental of a bass note is only 41-100 Hz, which laptop speakers can't play)
            const float h1 = std::sin (phase);
            const float h2 = 0.80f * std::exp (-t * 3.0f) * std::sin (2.0f * phase);
            const float h3 = 0.65f * std::exp (-t * 4.0f) * std::sin (3.0f * phase);
            const float h4 = 0.50f * std::exp (-t * 5.0f) * std::sin (4.0f * phase);
            const float h5 = 0.35f * std::exp (-t * 6.5f) * std::sin (5.0f * phase);
            const float h6 = 0.25f * std::exp (-t * 8.0f) * std::sin (6.0f * phase);
            const float s  = 0.22f * env * (h1 + h2 + h3 + h4 + h5 + h6);

            phase += twoPi * freq * dt;
            if (phase > twoPi)
                phase -= twoPi;

            left[i] += s * gain;
            if (right != nullptr)
                right[i] += s * gain;

            --samplesLeft;
            t += dt;
        }
    }

private:
    juce::SpinLock lock;
    std::vector<int> pending;
    float pendingBpm = 90.0f;
    bool hasPending = false;

    std::atomic<bool> playingFlag { false };
    std::atomic<int>  currentMidiNote { -1 };

    std::vector<int> sequence;
    bool active = false;
    int index = -1, samplesLeft = 0;
    float gain = 1.0f;
    float noteSeconds = 0.5f, freq = 0.0f, phase = 0.0f, t = 0.0f;
    double sampleRate = 44100.0;
};
