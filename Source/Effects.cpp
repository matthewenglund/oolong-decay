#include "Effects.h"

namespace
{
    constexpr float twoPi = juce::MathConstants<float>::twoPi;

    int powerOfTwoAtLeast (int n)
    {
        int size = 1;
        while (size < n) size <<= 1;
        return size;
    }
}

void FxChain::prepare (double sampleRate)
{
    sr = sampleRate;

    const int chSize = powerOfTwoAtLeast ((int) (0.05 * sr));    // 50 ms covers chorus and flanger
    const int dlSize = powerOfTwoAtLeast ((int) (2.1 * sr));     // up to 2 s of echo
    for (auto& b : chBuf) b.assign ((size_t) chSize, 0.0f);
    for (auto& b : dlBuf) b.assign ((size_t) dlSize, 0.0f);
    chMask = chSize - 1;
    dlMask = dlSize - 1;

    reverb.setSampleRate (sr);
    reset();
}

void FxChain::reset()
{
    for (auto& b : chBuf) std::fill (b.begin(), b.end(), 0.0f);
    for (auto& b : dlBuf) std::fill (b.begin(), b.end(), 0.0f);
    for (auto& z : phZ) z.fill (0.0f);
    phFeedback.fill (0.0f);
    dlDamp.fill (0.0f);
    dlSmoothed = 0.0f;
    dcIn.fill (0.0f);
    dcOut.fill (0.0f);
    reverb.reset();
}

float FxChain::readInterpolated (const std::vector<float>& buf, int mask, int writePos, float delaySamples)
{
    const float pos = (float) writePos - delaySamples;
    const int i0 = (int) std::floor (pos);
    const float frac = pos - (float) i0;
    const float a = buf[(size_t) (i0 & mask)];
    const float b = buf[(size_t) ((i0 + 1) & mask)];
    return a + frac * (b - a);
}

void FxChain::process (float* l, float* r, int n, const FxParams& p)
{
    // DC blocker (about 5 Hz): resonant and asymmetric patches can drift off centre
    const float coeff = 1.0f - (float) (juce::MathConstants<double>::twoPi * 5.0 / sr);
    float* chans[2] = { l, r };
    for (size_t ch = 0; ch < 2; ++ch)
        for (int i = 0; i < n; ++i)
        {
            const float x = chans[ch][i];
            dcOut[ch] = x - dcIn[ch] + coeff * dcOut[ch];
            dcIn[ch] = x;
            chans[ch][i] = dcOut[ch];
        }

    if (p.distMix > 0.0f) distortion (l, r, n, p);
    if (p.phMix > 0.0f)   phaser (l, r, n, p);
    if (p.chMix > 0.0f)   chorus (l, r, n, p);
    if (p.dlyMix > 0.0f)  echo (l, r, n, p);

    if (p.revMix > 0.0f)
    {
        if (! juce::exactlyEqual (revParams.roomSize, p.revSize) || ! juce::exactlyEqual (revParams.wetLevel, p.revMix * 0.33f))
        {
            revParams.roomSize = p.revSize;
            revParams.damping = 0.5f;
            revParams.width = 1.0f;
            revParams.wetLevel = p.revMix * 0.33f;
            revParams.dryLevel = 0.5f;   // JUCE scales dry by 2, so 0.5 is unity
            reverb.setParameters (revParams);
        }
        reverb.processStereo (l, r, n);
    }
}

void FxChain::distortion (float* l, float* r, int n, const FxParams& p)
{
    const float gain = 1.0f + p.distDrive * 24.0f;
    const float level = 0.6f;
    for (int i = 0; i < n; ++i)
    {
        l[i] += p.distMix * (dsp40::fastTanh (l[i] * gain) * level - l[i]);
        r[i] += p.distMix * (dsp40::fastTanh (r[i] * gain) * level - r[i]);
    }
}

void FxChain::phaser (float* l, float* r, int n, const FxParams& p)
{
    float* chans[2] = { l, r };
    for (int i = 0; i < n; ++i)
    {
        if ((i & 15) == 0)   // sweep the six all-pass stages at control rate
        {
            phPhase += 16.0f * p.phRate / (float) sr;
            if (phPhase >= 1.0f) phPhase -= 1.0f;
            for (int ch = 0; ch < 2; ++ch)
            {
                const float lfo = 0.5f + 0.5f * std::sin (twoPi * (phPhase + 0.25f * (float) ch));
                const float freq = 200.0f * std::pow (20.0f, lfo * p.phDepth);
                const float t = std::tan (juce::MathConstants<float>::pi * juce::jmin (freq, (float) sr * 0.45f) / (float) sr);
                phCoef[(size_t) ch] = (t - 1.0f) / (t + 1.0f);
            }
        }

        for (size_t ch = 0; ch < 2; ++ch)
        {
            const float dry = chans[ch][i];
            float y = dry + 0.5f * phFeedback[ch];
            for (auto& z : phZ[ch])
            {
                const float o = phCoef[ch] * y + z;
                z = y - phCoef[ch] * o;
                y = o;
            }
            phFeedback[ch] = y;
            chans[ch][i] = dry + p.phMix * (0.5f * (dry + y) - dry);
        }
    }
}

void FxChain::chorus (float* l, float* r, int n, const FxParams& p)
{
    const bool flanger = p.chMode == 1;
    const float baseMs = flanger ? 1.0f : 12.0f;
    const float depthMs = (flanger ? 4.0f : 8.0f) * p.chDepth;
    const float feedback = flanger ? 0.6f : 0.0f;
    const float msToSamples = 0.001f * (float) sr;
    const float inc = p.chRate / (float) sr;
    float* chans[2] = { l, r };

    for (int i = 0; i < n; ++i)
    {
        chPhase += inc;
        if (chPhase >= 1.0f) chPhase -= 1.0f;

        for (size_t ch = 0; ch < 2; ++ch)
        {
            const float mod = 0.5f + 0.5f * std::sin (twoPi * (chPhase + 0.25f * (float) ch));
            const float delay = (baseMs + depthMs * mod) * msToSamples;
            const float dry = chans[ch][i];
            const float wet = readInterpolated (chBuf[ch], chMask, chWrite, delay);
            chBuf[ch][(size_t) chWrite] = dry + feedback * wet;
            chans[ch][i] = dry + p.chMix * (wet - dry);
        }
        chWrite = (chWrite + 1) & chMask;
    }
}

void FxChain::echo (float* l, float* r, int n, const FxParams& p)
{
    const float target = juce::jlimit (1.0f, (float) dlMask - 2.0f, p.dlySeconds * (float) sr);
    if (dlSmoothed <= 0.0f)
        dlSmoothed = target;

    for (int i = 0; i < n; ++i)
    {
        dlSmoothed += 0.0005f * (target - dlSmoothed);   // tape-style glide when the time changes
        const float readL = readInterpolated (dlBuf[0], dlMask, dlWrite, dlSmoothed);
        const float readR = readInterpolated (dlBuf[1], dlMask, dlWrite, dlSmoothed);

        // Darken repeats a little each pass
        dlDamp[0] += 0.35f * (readL - dlDamp[0]);
        dlDamp[1] += 0.35f * (readR - dlDamp[1]);

        // Ping-pong: input enters on the left, each repeat swaps sides
        dlBuf[0][(size_t) dlWrite] = 0.5f * (l[i] + r[i]) + p.dlyFb * dlDamp[1];
        dlBuf[1][(size_t) dlWrite] = p.dlyFb * dlDamp[0];
        dlWrite = (dlWrite + 1) & dlMask;

        l[i] += p.dlyMix * readL;
        r[i] += p.dlyMix * readR;
    }
}
