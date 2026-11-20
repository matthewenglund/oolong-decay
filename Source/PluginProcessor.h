#pragma once

#include <JuceHeader.h>
#include "Voice.h"
#include "Effects.h"

// Every parameter id, in one list so the processor can index raw values without string lookups
#define OOLONGDECAY_PARAMS(X) \
    X(mode) X(voices) X(glide) X(bend) X(velSens) X(volume) \
    X(o1Wave) X(o1Oct) X(o1Pw) X(o1Level) X(subOct) X(subLevel) \
    X(o2Wave) X(o2Oct) X(o2Semi) X(o2Detune) X(o2Pw) X(o2Level) X(sync) X(xmod) X(noise) \
    X(cutoff) X(reso) X(fEnvAmt) X(keyTrack) X(drive) \
    X(fA) X(fD) X(fS) X(fR) X(aA) X(aD) X(aS) X(aR) \
    X(lfoWave) X(lfoRate) X(lfoSync) X(lfoDiv) X(lfoPitch) X(lfoCutoff) X(lfoPwm) \
    X(seqOn) X(seqDiv) X(seqSteps) X(seqGate) \
    X(seq1) X(seq2) X(seq3) X(seq4) X(seq5) X(seq6) X(seq7) X(seq8) \
    X(distDrive) X(distMix) X(phRate) X(phDepth) X(phMix) \
    X(chMode) X(chRate) X(chDepth) X(chMix) \
    X(dlyTime) X(dlyFb) X(dlyMix) X(revSize) X(revMix)

namespace pid
{
    #define OOLONGDECAY_ENUM(name) name,
    enum : int { OOLONGDECAY_PARAMS (OOLONGDECAY_ENUM) count };
    #undef OOLONGDECAY_ENUM
}

class OolongDecayProcessor : public juce::AudioProcessor
{
public:
    static constexpr int maxVoices = 16;
    static constexpr int numSeqSteps = 8;
    enum VoiceMode { modeMono, modeDuo, modePoly };

    OolongDecayProcessor();
    ~OolongDecayProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }

    // Factory presets are exposed as host programs too
    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    // Message thread. Resets every parameter to its default, then applies the preset.
    // Returns how many preset values named an unknown parameter (0 when the preset is valid).
    int applyPreset (int index);

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Read by the editor to highlight the playing sequencer step (-1 when idle)
    std::atomic<int> seqStepUi { -1 };

    static juce::String paramId (int index);
    static juce::StringArray waveNames()  { return { "Saw", "Square", "Pulse", "Triangle" }; }
    static juce::StringArray lfoWaveNames() { return { "Sine", "Triangle", "Saw", "Square", "S+H" }; }
    static juce::StringArray lfoDivNames()  { return { "1/1", "1/2", "1/4", "1/8", "1/16", "1/4T", "1/8T", "1/16T" }; }
    static juce::StringArray seqDivNames()  { return { "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32" }; }
    static juce::StringArray echoNames()    { return { "1/16", "1/8T", "1/8", "1/8D", "1/4T", "1/4", "1/4D", "1/2" }; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    float get (int index) const { return raw[(size_t) index]->load (std::memory_order_relaxed); }

    void render (float* left, int start, int numSamples);
    void handleMidi (const juce::MidiMessage&);
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void releaseNote (int note);
    void allNotesOff (bool hard);
    Voice& pickVoice (int note);
    void heldRange (float& low, float& high, float& last) const;
    void updateLfo (int numSamples, double ppq);
    void updateSequencer (int numSamples, double ppq);

    std::array<std::atomic<float>*, pid::count> raw {};

    std::array<Voice, maxVoices> voices;
    FxChain fx;
    SynthParams sp;
    FxParams fxp;
    ModState mod;

    // Block-level snapshot
    int voiceMode = modePoly, voiceCount = 8, lastVoiceMode = -1;
    double sr = 44100.0, bpm = 120.0, beatsPerSample = 0.0, ppqStart = 0.0;
    bool hostPlaying = false;

    // Keys and pedal
    std::array<int, 128> held {};
    int heldCount = 0;
    std::array<bool, 128> sustained {};
    bool sustainDown = false;
    juce::uint32 ageCounter = 0;
    float pitchBend = 0.0f, modWheel = 0.0f;

    // LFO
    float lfoPhase = 0.0f, lfoHold = 0.0f, lfoValue = 0.0f;
    juce::Random lfoRandom;

    // Sequencer
    double seqFreePpq = 0.0;
    int seqStep = -1;
    bool seqGateOpen = false;

    float lastGain = 0.5f;
    int currentProgram = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (OolongDecayProcessor)
};
