#include "Presets.h"

// Choice indexes, for reading the tables below:
//   mode: 0 Mono, 1 Duo, 2 Poly          waves: 0 Saw, 1 Square, 2 Pulse, 3 Triangle
//   lfoWave: 0 Sine .. 4 S+H             lfoDiv: 0 1/1, 1 1/2, 2 1/4, 3 1/8, 4 1/16
//   seqDiv: 3 = 1/16                     dlyTime: 2 1/8, 3 1/8D, 5 1/4    chMode: 0 Chorus, 1 Flanger
const std::vector<Preset>& factoryPresets()
{
    static const std::vector<Preset> presets {
        { "Init", {} },

        { "Duo Lead", {
            { "mode", 1 }, { "o2Wave", 1 }, { "o2Detune", 0 }, { "glide", 0.08f },
            { "cutoff", 1800 }, { "reso", 0.35f }, { "fEnvAmt", 0.45f },
            { "fD", 0.4f }, { "fS", 0.3f }, { "aS", 0.9f },
            { "lfoPitch", 0.15f }, { "lfoRate", 5.5f },
            { "dlyMix", 0.2f }, { "revMix", 0.15f } } },

        { "Sync Scream", {
            { "mode", 0 }, { "sync", 1 }, { "o2Oct", 1 }, { "o2Semi", 5 }, { "o1Level", 0.2f }, { "o2Level", 0.9f },
            { "xmod", 0.15f }, { "glide", 0.05f }, { "cutoff", 3000 }, { "reso", 0.3f }, { "fEnvAmt", 0.6f },
            { "fD", 0.6f }, { "fS", 0.2f }, { "distDrive", 0.3f }, { "distMix", 0.5f }, { "dlyMix", 0.15f } } },

        { "Sub Bass", {
            { "mode", 0 }, { "o1Wave", 1 }, { "o1Oct", -1 }, { "subLevel", 0.8f }, { "o2Level", 0 },
            { "cutoff", 400 }, { "reso", 0.15f }, { "fEnvAmt", 0.3f }, { "fD", 0.25f }, { "fS", 0 },
            { "aA", 0.002f }, { "aD", 0.3f }, { "aS", 1 }, { "aR", 0.08f }, { "keyTrack", 0.3f }, { "drive", 0.3f } } },

        { "Poly Pluck", {
            { "o2Detune", 9 }, { "cutoff", 600 }, { "reso", 0.25f }, { "fEnvAmt", 0.65f },
            { "fA", 0.001f }, { "fD", 0.35f }, { "fS", 0 }, { "fR", 0.3f },
            { "aA", 0.001f }, { "aD", 0.6f }, { "aS", 0 }, { "aR", 0.4f },
            { "chMix", 0.35f }, { "revMix", 0.25f }, { "dlyMix", 0.15f } } },

        { "Brass Stab", {
            { "voices", 6 }, { "o2Detune", 12 }, { "cutoff", 700 }, { "reso", 0.1f }, { "fEnvAmt", 0.55f },
            { "fA", 0.05f }, { "fD", 0.5f }, { "fS", 0.35f }, { "aA", 0.02f }, { "aS", 0.85f }, { "aR", 0.25f },
            { "revMix", 0.2f } } },

        { "S+H Bloops", {
            { "mode", 0 }, { "o1Wave", 2 }, { "o1Pw", 0.3f }, { "o2Level", 0.3f }, { "o2Oct", 1 },
            { "lfoWave", 4 }, { "lfoSync", 1 }, { "lfoDiv", 4 }, { "lfoCutoff", 0.7f },
            { "cutoff", 900 }, { "reso", 0.7f }, { "fEnvAmt", 0.2f },
            { "dlyMix", 0.3f }, { "dlyFb", 0.45f }, { "dlyTime", 3 } } },

        { "Seq Bass", {
            { "mode", 0 }, { "seqOn", 1 }, { "seqDiv", 3 }, { "seqGate", 0.5f },
            { "seq3", 12 }, { "seq5", 7 }, { "seq7", 10 }, { "seq8", 12 },
            { "subLevel", 0.5f }, { "o2Level", 0.4f }, { "o2Detune", 4 },
            { "cutoff", 500 }, { "reso", 0.55f }, { "fEnvAmt", 0.55f }, { "fD", 0.18f }, { "fS", 0 },
            { "aD", 0.25f }, { "aS", 0.4f }, { "aR", 0.05f }, { "drive", 0.5f },
            { "distDrive", 0.2f }, { "distMix", 0.3f } } },

        { "Phased Strings", {
            { "voices", 10 }, { "o2Detune", 14 }, { "cutoff", 2400 }, { "reso", 0.05f }, { "fEnvAmt", 0 },
            { "aA", 0.6f }, { "aD", 1 }, { "aS", 0.85f }, { "aR", 1.2f },
            { "phMix", 0.7f }, { "phRate", 0.15f }, { "phDepth", 0.8f },
            { "chMix", 0.4f }, { "revMix", 0.35f }, { "revSize", 0.8f } } },

        { "Echo Lead", {
            { "mode", 0 }, { "o1Wave", 2 }, { "o1Pw", 0.2f }, { "o2Oct", 1 }, { "o2Level", 0.4f }, { "glide", 0.06f },
            { "cutoff", 2200 }, { "reso", 0.4f }, { "fEnvAmt", 0.3f },
            { "lfoPitch", 0.2f }, { "lfoRate", 5 },
            { "dlyMix", 0.4f }, { "dlyFb", 0.55f }, { "dlyTime", 3 }, { "revMix", 0.25f } } },

        { "Wobble Bass", {
            { "mode", 0 }, { "o2Wave", 1 }, { "o2Oct", -1 }, { "subLevel", 0.5f },
            { "cutoff", 300 }, { "reso", 0.6f }, { "fEnvAmt", 0.1f },
            { "lfoCutoff", 0.8f }, { "lfoSync", 1 }, { "lfoDiv", 3 },
            { "drive", 0.6f }, { "distDrive", 0.35f }, { "distMix", 0.6f } } },

        { "Soft Pad", {
            { "voices", 12 }, { "o1Wave", 3 }, { "o2Detune", 6 },
            { "cutoff", 1500 }, { "reso", 0.15f }, { "fEnvAmt", 0.2f }, { "fA", 1.2f }, { "fD", 2 }, { "fS", 0.6f },
            { "aA", 0.9f }, { "aS", 0.9f }, { "aR", 2.5f },
            { "lfoCutoff", 0.1f }, { "lfoRate", 0.2f },
            { "chMix", 0.5f }, { "revMix", 0.45f }, { "revSize", 0.9f } } },

        { "Acid Line", {
            { "mode", 0 }, { "glide", 0.05f }, { "o2Level", 0 },
            { "cutoff", 350 }, { "reso", 0.82f }, { "fEnvAmt", 0.7f }, { "fD", 0.22f }, { "fS", 0 }, { "aS", 0.8f },
            { "seqOn", 1 }, { "seqGate", 0.6f },
            { "seq2", 12 }, { "seq4", 3 }, { "seq6", -2 }, { "seq7", 7 }, { "seq8", 10 },
            { "distDrive", 0.4f }, { "distMix", 0.4f }, { "dlyMix", 0.2f } } },

        { "Chorus Keys", {
            { "o1Wave", 2 }, { "o1Pw", 0.35f }, { "o2Wave", 3 }, { "o2Oct", 1 }, { "o2Level", 0.4f },
            { "cutoff", 1800 }, { "reso", 0.1f }, { "fEnvAmt", 0.25f }, { "fD", 0.8f }, { "fS", 0.4f },
            { "aA", 0.003f }, { "aD", 1.5f }, { "aS", 0.5f }, { "aR", 0.5f },
            { "lfoPwm", 0.3f }, { "lfoRate", 0.7f },
            { "chMix", 0.6f }, { "chDepth", 0.7f }, { "revMix", 0.2f } } },

        { "Noise Sweep", {
            { "voices", 4 }, { "o1Level", 0 }, { "o2Level", 0 }, { "noise", 1 },
            { "cutoff", 300 }, { "reso", 0.75f }, { "fEnvAmt", 0.8f }, { "fA", 2 }, { "fD", 3 }, { "fS", 0 },
            { "aA", 1.5f }, { "aD", 3 }, { "aS", 0 }, { "aR", 2 },
            { "phMix", 0.5f }, { "revMix", 0.5f } } },

        { "Cross Bell", {
            { "o1Wave", 3 }, { "o2Wave", 3 }, { "o2Oct", 1 }, { "o2Semi", 7 }, { "xmod", 0.45f }, { "o2Level", 0.3f },
            { "cutoff", 6000 }, { "reso", 0 }, { "fEnvAmt", 0 }, { "keyTrack", 1 },
            { "aA", 0.001f }, { "aD", 2 }, { "aS", 0 }, { "aR", 1.5f },
            { "revMix", 0.35f }, { "chMix", 0.2f } } },
    };
    return presets;
}
