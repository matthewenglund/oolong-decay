#pragma once

#include "DspUtil.h"
#include <vector>

struct FxParams
{
    float distDrive = 0.0f, distMix = 0.0f;
    float phRate = 0.3f, phDepth = 0.7f, phMix = 0.0f;
    int chMode = 0;   // 0 chorus, 1 flanger
    float chRate = 0.6f, chDepth = 0.5f, chMix = 0.0f;
    float dlySeconds = 0.375f, dlyFb = 0.35f, dlyMix = 0.0f;
    float revSize = 0.6f, revMix = 0.0f;
};

// Distortion > phaser > chorus/flanger > ping-pong echo > reverb, on the summed voices.
// Each stage is skipped entirely while its mix is at zero.
class FxChain
{
public:
    void prepare (double sampleRate);
    void reset();
    void process (float* left, float* right, int numSamples, const FxParams&);

private:
    void distortion (float* l, float* r, int n, const FxParams&);
    void phaser (float* l, float* r, int n, const FxParams&);
    void chorus (float* l, float* r, int n, const FxParams&);
    void echo (float* l, float* r, int n, const FxParams&);

    static float readInterpolated (const std::vector<float>& buf, int mask, int writePos, float delaySamples);

    double sr = 44100.0;

    float phPhase = 0.0f;
    std::array<std::array<float, 6>, 2> phZ {};
    std::array<float, 2> phFeedback {}, phCoef {};

    std::array<std::vector<float>, 2> chBuf;
    int chMask = 0, chWrite = 0;
    float chPhase = 0.0f;

    std::array<std::vector<float>, 2> dlBuf;
    int dlMask = 0, dlWrite = 0;
    float dlSmoothed = 0.0f;
    std::array<float, 2> dlDamp {};

    std::array<float, 2> dcIn {}, dcOut {};

    juce::Reverb reverb;
    juce::Reverb::Parameters revParams;
};
