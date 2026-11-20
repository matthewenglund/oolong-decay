#pragma once

#include "DspUtil.h"

enum Waveform { waveSaw, waveSquare, wavePulse, waveTriangle };

struct EnvCoeffs
{
    float attackInc = 0.01f, decayCoef = 0.99f, sustain = 1.0f, releaseCoef = 0.99f;

    void set (float attackS, float decayS, float sustainLevel, float releaseS, double sr)
    {
        attackInc = 1.0f / (float) (juce::jmax (0.0005f, attackS) * sr);
        decayCoef = (float) std::exp (-4.6 / (juce::jmax (0.001f, decayS) * sr));
        sustain = sustainLevel;
        releaseCoef = (float) std::exp (-4.6 / (juce::jmax (0.001f, releaseS) * sr));
    }
};

// Everything a voice needs from the parameters, snapshotted once per block
struct SynthParams
{
    int wave1 = waveSaw, wave2 = waveSaw;
    float osc1Semis = 0.0f, osc2Semis = 0.0f;   // octave/semi/detune offsets
    float pw1 = 0.5f, pw2 = 0.5f;
    float level1 = 0.8f, level2 = 0.6f, subLevel = 0.0f, subDiv = 0.5f, noise = 0.0f;
    bool sync = false;
    float xmod = 0.0f;
    float cutoff = 2500.0f, reso = 0.2f, envAmt = 0.4f, keyTrack = 0.5f, drive = 1.0f;
    EnvCoeffs fenv, aenv;
    float velSens = 0.5f;
    float glideCoef = 0.0f;   // per-sample one-pole coefficient, 0 = no glide
    float lfoCutoff = 0.0f, lfoPwm = 0.0f;
};

// Values shared by all voices that change during a block (control rate)
struct ModState
{
    float lfo = 0.0f;            // -1..1
    float vibratoSemis = 0.0f;   // LFO pitch depth incl. mod wheel
    float seqTranspose = 0.0f;
    float bendSemis = 0.0f;
};

class Envelope
{
public:
    void noteOn()  { stage = attack; }
    void noteOff() { if (stage != idle) stage = release; }
    void reset()   { stage = idle; level = 0.0f; }
    bool isIdle() const { return stage == idle; }
    float getLevel() const { return level; }

    float next (const EnvCoeffs& c)
    {
        switch (stage)
        {
            case attack:   // linear rise from wherever it is, so retriggers do not click
                level += c.attackInc;
                if (level >= 1.0f) { level = 1.0f; stage = decay; }
                break;
            case decay:    // exponential fall that settles at the sustain level
                level = c.sustain + c.decayCoef * (level - c.sustain);
                break;
            case release:
                level *= c.releaseCoef;
                if (level < 1.0e-4f) { level = 0.0f; stage = idle; }
                break;
            case idle:
                break;
        }
        return level;
    }

private:
    enum Stage { idle, attack, decay, release };
    Stage stage = idle;
    float level = 0.0f;
};

// Four-pole low-pass in the spirit of the SSM2040: four one-pole stages with
// global resonance feedback, solved without a unit delay (zero-delay feedback)
// so cutoff and resonance track accurately, and soft saturation at the input.
class FourPoleFilter
{
public:
    void reset() { s = { 0.0f, 0.0f, 0.0f, 0.0f }; }

    void set (float cutoffHz, float reso, double sr)
    {
        const float fc = juce::jlimit (20.0f, (float) (sr * 0.45), cutoffHz);
        const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
        G = g / (1.0f + g);
        k = reso * 4.1f;   // self-oscillates just below the top of the range
    }

    float process (float x)
    {
        const float G2 = G * G, G3 = G2 * G, G4 = G3 * G;
        const float S = (1.0f - G) * (G3 * s[0] + G2 * s[1] + G * s[2] + s[3]);
        // Partial bass compensation: resonance thins the low end, as on the hardware, but not fully
        float u = (x * (1.0f + 0.5f * k) - k * S) / (1.0f + k * G4);
        u = dsp40::fastTanh (u);

        for (auto& state : s)
        {
            const float v = (u - state) * G;
            const float y = v + state;
            state = y + v;
            u = y;
        }
        return u;
    }

private:
    std::array<float, 4> s {};
    float G = 0.5f, k = 0.0f;
};

class Voice
{
public:
    void prepare (double sampleRate);

    // pitch1 drives osc 1 and the sub, pitch2 drives osc 2 (they differ only in Duo mode)
    void start (float pitch1, float pitch2, float velocity, bool retrigger);
    void setTargets (float p1, float p2) { target1 = p1; target2 = p2; }
    void retrigger();   // restart envelopes (sequencer steps)
    void gateOff();     // release envelopes
    void kill();

    bool isActive() const { return active; }
    void render (float* out, int numSamples, const SynthParams&, const ModState&);

    int note = -1;
    bool keyDown = false;
    juce::uint32 age = 0;

private:
    float nextNoise()
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        return (float) (juce::int32) seed * 4.656612873e-10f;
    }

    double sr = 44100.0;
    bool active = false, hasPlayed = false;
    float target1 = 60.0f, target2 = 60.0f, pitch1 = 60.0f, pitch2 = 60.0f;
    float velocity = 1.0f;
    float phase1 = 0.0f, phase2 = 0.0f, phaseSub = 0.0f, lastOsc2 = 0.0f;
    juce::uint32 seed = 0x9e3779b9u;
    Envelope fenv, aenv;
    FourPoleFilter filter;
};
