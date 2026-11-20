#include "Voice.h"

namespace
{
    inline float oscillator (int wave, float phase, float dt, float pw)
    {
        switch (wave)
        {
            case waveSaw:
                return 2.0f * phase - 1.0f - dsp40::polyBlep (phase, dt);
            case waveTriangle:   // harmonics fall off fast enough that a naive triangle barely aliases
                return 4.0f * std::abs (phase - 0.5f) - 1.0f;
            case waveSquare:
                pw = 0.5f;
                [[fallthrough]];
            default:
            {
                float v = phase < pw ? 1.0f : -1.0f;
                v += dsp40::polyBlep (phase, dt);
                float t = phase - pw;
                if (t < 0.0f) t += 1.0f;
                v -= dsp40::polyBlep (t, dt);
                return v - (2.0f * pw - 1.0f);   // remove the DC offset of narrow pulses
            }
        }
    }
}

void Voice::prepare (double sampleRate)
{
    sr = sampleRate;
    seed ^= (juce::uint32) reinterpret_cast<juce::pointer_sized_uint> (this);
    kill();
}

void Voice::start (float p1, float p2, float vel, bool retrig)
{
    target1 = p1;
    target2 = p2;
    if (! hasPlayed)
    {
        pitch1 = p1;
        pitch2 = p2;
        hasPlayed = true;
    }
    if (retrig || ! active)
    {
        velocity = vel;
        active = true;
        fenv.noteOn();
        aenv.noteOn();
    }
}

void Voice::retrigger()
{
    active = true;
    fenv.noteOn();
    aenv.noteOn();
}

void Voice::gateOff()
{
    fenv.noteOff();
    aenv.noteOff();
}

void Voice::kill()
{
    active = false;
    keyDown = false;
    note = -1;
    fenv.reset();
    aenv.reset();
    filter.reset();
}

void Voice::render (float* out, int numSamples, const SynthParams& p, const ModState& m)
{
    if (! active)
        return;

    // Control rate (once per call, calls are at most 16 samples): glide, pitch, cutoff
    if (p.glideCoef > 0.0f)
    {
        const float c = std::pow (p.glideCoef, (float) numSamples);
        pitch1 = target1 + c * (pitch1 - target1);
        pitch2 = target2 + c * (pitch2 - target2);
    }
    else
    {
        pitch1 = target1;
        pitch2 = target2;
    }

    const float common = m.bendSemis + m.seqTranspose + m.lfo * m.vibratoSemis;
    const float nyquistDt = 0.45f;
    const float dt1 = juce::jmin (nyquistDt, dsp40::midiToHz (pitch1 + p.osc1Semis + common) / (float) sr);
    const float dt2 = juce::jmin (nyquistDt, dsp40::midiToHz (pitch2 + p.osc2Semis + common) / (float) sr);
    const float pwm = m.lfo * p.lfoPwm * 0.4f;
    const float pw1 = juce::jlimit (0.05f, 0.95f, p.pw1 + pwm);
    const float pw2 = juce::jlimit (0.05f, 0.95f, p.pw2 + pwm);

    const float octaves = p.envAmt * 6.0f * fenv.getLevel()
                        + m.lfo * p.lfoCutoff * 3.0f
                        + p.keyTrack * (pitch1 + m.seqTranspose - 60.0f) / 12.0f;
    filter.set (p.cutoff * std::exp2 (octaves), p.reso, sr);

    const float velGain = 1.0f - p.velSens * (1.0f - velocity);
    const float makeup = 1.0f / std::sqrt (p.drive);

    for (int i = 0; i < numSamples; ++i)
    {
        fenv.next (p.fenv);
        const float amp = aenv.next (p.aenv);

        const float o2 = oscillator (p.wave2, phase2, dt2, pw2);
        phase2 += dt2;
        if (phase2 >= 1.0f) phase2 -= 1.0f;

        // Cross-mod: osc 2 bends osc 1's pitch at audio rate (FM-style metallic tones)
        const float dtm = p.xmod > 0.0f ? juce::jmin (nyquistDt, dt1 * std::exp2 (p.xmod * 2.0f * lastOsc2)) : dt1;
        lastOsc2 = o2;

        const float o1 = oscillator (p.wave1, phase1, dtm, pw1);
        phase1 += dtm;
        if (phase1 >= 1.0f)
        {
            phase1 -= 1.0f;
            if (p.sync)   // hard sync: osc 2 restarts with osc 1
                phase2 = phase1 * (dt2 / dtm);
        }

        const float dts = dtm * p.subDiv;
        const float sub = oscillator (waveSquare, phaseSub, dts, 0.5f);
        phaseSub += dts;
        if (phaseSub >= 1.0f) phaseSub -= 1.0f;

        const float x = 0.5f * (p.level1 * o1 + p.level2 * o2 + p.subLevel * sub + p.noise * nextNoise());
        out[i] += filter.process (x * p.drive) * makeup * amp * velGain * 0.6f;
    }

    if (aenv.isIdle())
    {
        active = false;
        filter.reset();
    }
}
