#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

namespace
{
    using Attr = juce::AudioParameterFloatAttributes;

    constexpr const char* ids[] = {
        #define OOLONGDECAY_NAME(name) #name,
        OOLONGDECAY_PARAMS (OOLONGDECAY_NAME)
        #undef OOLONGDECAY_NAME
    };

    constexpr double lfoDivBeats[] = { 4.0, 2.0, 1.0, 0.5, 0.25, 2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0 };
    constexpr double seqDivBeats[] = { 1.0, 0.5, 1.0 / 3.0, 0.25, 1.0 / 6.0, 0.125 };
    constexpr double echoBeats[]   = { 0.25, 1.0 / 3.0, 0.5, 0.75, 2.0 / 3.0, 1.0, 1.5, 2.0 };

    Attr percent()
    {
        return Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; });
    }

    Attr bipolarPercent()
    {
        return Attr().withStringFromValueFunction ([] (float v, int)
        {
            const int n = juce::roundToInt (v * 100.0f);
            return (n > 0 ? "+" : "") + juce::String (n) + "%";
        });
    }

    Attr seconds()
    {
        return Attr().withStringFromValueFunction ([] (float v, int)
        {
            return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
        });
    }

    Attr hertz()
    {
        return Attr().withStringFromValueFunction ([] (float v, int)
        {
            if (v >= 1000.0f) return juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + "k";
            return juce::String (v, v < 10.0f ? 2 : (v < 100.0f ? 1 : 0)) + (v < 100.0f ? " Hz" : "");
        });
    }

    juce::AudioParameterIntAttributes signedInt (const juce::String& suffix = {})
    {
        return juce::AudioParameterIntAttributes().withStringFromValueFunction ([suffix] (int v, int)
        {
            return (v > 0 ? "+" : "") + juce::String (v) + suffix;
        });
    }

    juce::NormalisableRange<float> skewed (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    }
}

juce::String OolongDecayProcessor::paramId (int index) { return ids[index]; }

OolongDecayProcessor::OolongDecayProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (int i = 0; i < pid::count; ++i)
    {
        raw[(size_t) i] = apvts.getRawParameterValue (ids[i]);
        jassert (raw[(size_t) i] != nullptr);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout OolongDecayProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&] (const char* id, const char* name, NormalisableRange<float> range, float def, Attr attr)
    {
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def, attr));
    };
    auto addChoice = [&] (const char* id, const char* name, const StringArray& choices, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, choices, def));
    };
    auto addInt = [&] (const char* id, const char* name, int lo, int hi, int def, AudioParameterIntAttributes attr = {})
    {
        layout.add (std::make_unique<AudioParameterInt> (ParameterID { id, 1 }, name, lo, hi, def, attr));
    };
    auto addBool = [&] (const char* id, const char* name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };
    const NormalisableRange<float> unit (0.0f, 1.0f);

    // Voice
    addChoice ("mode", "Voice Mode", { "Mono", "Duo", "Poly" }, modePoly);
    addInt ("voices", "Voices", 1, maxVoices, 8);
    addFloat ("glide", "Glide", skewed (0.0f, 2.0f, 0.2f), 0.0f, seconds());
    addInt ("bend", "Bend Range", 0, 12, 2, juce::AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return juce::String (v) + " st"; }));
    addFloat ("velSens", "Velocity", unit, 0.5f, percent());
    addFloat ("volume", "Volume", NormalisableRange<float> (-36.0f, 6.0f), -6.0f,
              Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 1) + " dB"; }));

    // Oscillator 1 and sub
    addChoice ("o1Wave", "Osc1 Wave", waveNames(), waveSaw);
    addInt ("o1Oct", "Osc1 Octave", -2, 2, 0, signedInt());
    addFloat ("o1Pw", "Osc1 PW", NormalisableRange<float> (0.05f, 0.5f), 0.35f, percent());
    addFloat ("o1Level", "Osc1 Level", unit, 0.8f, percent());
    addChoice ("subOct", "Sub Octave", { "-1 Oct", "-2 Oct" }, 0);
    addFloat ("subLevel", "Sub Level", unit, 0.0f, percent());

    // Oscillator 2 and noise
    addChoice ("o2Wave", "Osc2 Wave", waveNames(), waveSaw);
    addInt ("o2Oct", "Osc2 Octave", -2, 2, 0, signedInt());
    addInt ("o2Semi", "Osc2 Semi", -12, 12, 0, signedInt());
    addFloat ("o2Detune", "Osc2 Detune", NormalisableRange<float> (-50.0f, 50.0f), 7.0f,
              Attr().withStringFromValueFunction ([] (float v, int) { const int c = juce::roundToInt (v); return (c > 0 ? "+" : "") + juce::String (c) + " ct"; }));
    addFloat ("o2Pw", "Osc2 PW", NormalisableRange<float> (0.05f, 0.5f), 0.35f, percent());
    addFloat ("o2Level", "Osc2 Level", unit, 0.6f, percent());
    addBool ("sync", "Osc2 Sync", false);
    addFloat ("xmod", "Cross Mod", unit, 0.0f, percent());
    addFloat ("noise", "Noise Level", unit, 0.0f, percent());

    // Filter
    addFloat ("cutoff", "Filter Cutoff", skewed (20.0f, 20000.0f, 1000.0f), 2500.0f, hertz());
    addFloat ("reso", "Filter Reso", unit, 0.2f, percent());
    addFloat ("fEnvAmt", "Filter Env Amt", NormalisableRange<float> (-1.0f, 1.0f), 0.4f, bipolarPercent());
    addFloat ("keyTrack", "Key Track", unit, 0.5f, percent());
    addFloat ("drive", "Filter Drive", unit, 0.2f, percent());

    // Envelopes
    const auto attackRange = skewed (0.001f, 10.0f, 0.5f);
    const auto timeRange = skewed (0.005f, 10.0f, 0.8f);
    addFloat ("fA", "Filter Attack", attackRange, 0.005f, seconds());
    addFloat ("fD", "Filter Decay", timeRange, 0.5f, seconds());
    addFloat ("fS", "Filter Sustain", unit, 0.4f, percent());
    addFloat ("fR", "Filter Release", timeRange, 0.4f, seconds());
    addFloat ("aA", "Amp Attack", attackRange, 0.005f, seconds());
    addFloat ("aD", "Amp Decay", timeRange, 0.4f, seconds());
    addFloat ("aS", "Amp Sustain", unit, 0.8f, percent());
    addFloat ("aR", "Amp Release", timeRange, 0.3f, seconds());

    // LFO
    addChoice ("lfoWave", "LFO Wave", lfoWaveNames(), 0);
    addFloat ("lfoRate", "LFO Rate", skewed (0.05f, 30.0f, 4.0f), 4.0f, hertz());
    addBool ("lfoSync", "LFO Sync", false);
    addChoice ("lfoDiv", "LFO Division", lfoDivNames(), 2);
    addFloat ("lfoPitch", "LFO > Pitch", skewed (0.0f, 12.0f, 1.0f), 0.0f,
              Attr().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2) + " st"; }));
    addFloat ("lfoCutoff", "LFO > Cutoff", unit, 0.0f, percent());
    addFloat ("lfoPwm", "LFO > PWM", unit, 0.0f, percent());

    // Sequencer
    addBool ("seqOn", "Seq On", false);
    addChoice ("seqDiv", "Seq Division", seqDivNames(), 3);
    addInt ("seqSteps", "Seq Steps", 1, numSeqSteps, numSeqSteps);
    addFloat ("seqGate", "Seq Gate", NormalisableRange<float> (0.1f, 1.0f), 0.5f, percent());
    for (int s = 1; s <= numSeqSteps; ++s)
        addInt (("seq" + String (s)).toRawUTF8(), ("Seq Step " + String (s)).toRawUTF8(), -12, 12, 0, signedInt());

    // Effects
    addFloat ("distDrive", "Dist Drive", unit, 0.3f, percent());
    addFloat ("distMix", "Dist Mix", unit, 0.0f, percent());
    addFloat ("phRate", "Phaser Rate", skewed (0.02f, 5.0f, 0.5f), 0.3f, hertz());
    addFloat ("phDepth", "Phaser Depth", unit, 0.7f, percent());
    addFloat ("phMix", "Phaser Mix", unit, 0.0f, percent());
    addChoice ("chMode", "Chorus Mode", { "Chorus", "Flanger" }, 0);
    addFloat ("chRate", "Chorus Rate", skewed (0.02f, 5.0f, 0.6f), 0.6f, hertz());
    addFloat ("chDepth", "Chorus Depth", unit, 0.5f, percent());
    addFloat ("chMix", "Chorus Mix", unit, 0.0f, percent());
    addChoice ("dlyTime", "Echo Time", echoNames(), 3);
    addFloat ("dlyFb", "Echo Feedback", NormalisableRange<float> (0.0f, 0.95f), 0.35f, percent());
    addFloat ("dlyMix", "Echo Mix", unit, 0.0f, percent());
    addFloat ("revSize", "Reverb Size", unit, 0.6f, percent());
    addFloat ("revMix", "Reverb Mix", unit, 0.0f, percent());

    return layout;
}

bool OolongDecayProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void OolongDecayProcessor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    for (auto& v : voices)
        v.prepare (sr);
    fx.prepare (sr);
    heldCount = 0;
    sustained.fill (false);
    sustainDown = false;
    seqStep = -1;
    seqFreePpq = 0.0;
    lfoPhase = 0.0f;
    lastGain = juce::Decibels::decibelsToGain (get (pid::volume));
}

//==============================================================================
// Block processing

void OolongDecayProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    // Real-time rules: no allocation, no locks, no logging in here.
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    // Snapshot parameters once per block
    voiceMode = juce::jlimit (0, 2, (int) get (pid::mode));
    voiceCount = juce::jlimit (1, maxVoices, (int) get (pid::voices));
    if (voiceMode != lastVoiceMode)
    {
        allNotesOff (true);
        lastVoiceMode = voiceMode;
    }
    if (voiceMode == modePoly)
        for (int i = voiceCount; i < maxVoices; ++i)
            if (voices[(size_t) i].keyDown)
            {
                voices[(size_t) i].keyDown = false;
                voices[(size_t) i].gateOff();
            }

    sp.wave1 = (int) get (pid::o1Wave);
    sp.wave2 = (int) get (pid::o2Wave);
    sp.osc1Semis = 12.0f * get (pid::o1Oct);
    sp.osc2Semis = 12.0f * get (pid::o2Oct) + get (pid::o2Semi) + get (pid::o2Detune) * 0.01f;
    sp.pw1 = get (pid::o1Pw);
    sp.pw2 = get (pid::o2Pw);
    sp.level1 = get (pid::o1Level);
    sp.level2 = get (pid::o2Level);
    sp.subLevel = get (pid::subLevel);
    sp.subDiv = get (pid::subOct) < 0.5f ? 0.5f : 0.25f;
    sp.noise = get (pid::noise);
    sp.sync = get (pid::sync) > 0.5f;
    sp.xmod = get (pid::xmod);
    sp.cutoff = get (pid::cutoff);
    sp.reso = get (pid::reso);
    sp.envAmt = get (pid::fEnvAmt);
    sp.keyTrack = get (pid::keyTrack);
    sp.drive = 1.0f + 4.0f * get (pid::drive);
    sp.fenv.set (get (pid::fA), get (pid::fD), get (pid::fS), get (pid::fR), sr);
    sp.aenv.set (get (pid::aA), get (pid::aD), get (pid::aS), get (pid::aR), sr);
    sp.velSens = get (pid::velSens);
    const float glide = get (pid::glide);
    sp.glideCoef = glide < 0.001f ? 0.0f : (float) std::exp (-1.0 / (glide * 0.3 * sr));
    sp.lfoCutoff = get (pid::lfoCutoff);
    sp.lfoPwm = get (pid::lfoPwm);

    // Tempo and position: follow the host while playing, free-run when stopped
    bpm = 120.0;
    hostPlaying = false;
    ppqStart = 0.0;
    if (auto* playHead = getPlayHead())
        if (auto pos = playHead->getPosition())
        {
            if (auto hostBpm = pos->getBpm())
                bpm = *hostBpm;
            if (pos->getIsPlaying())
                if (auto ppq = pos->getPpqPosition())
                {
                    hostPlaying = true;
                    ppqStart = *ppq;
                }
        }
    bpm = juce::jlimit (20.0, 999.0, bpm);
    beatsPerSample = bpm / (60.0 * sr);

    fxp.distDrive = get (pid::distDrive);
    fxp.distMix = get (pid::distMix);
    fxp.phRate = get (pid::phRate);
    fxp.phDepth = get (pid::phDepth);
    fxp.phMix = get (pid::phMix);
    fxp.chMode = (int) get (pid::chMode);
    fxp.chRate = get (pid::chRate);
    fxp.chDepth = get (pid::chDepth);
    fxp.chMix = get (pid::chMix);
    fxp.dlySeconds = (float) (echoBeats[juce::jlimit (0, 7, (int) get (pid::dlyTime))] * 60.0 / bpm);
    fxp.dlyFb = get (pid::dlyFb);
    fxp.dlyMix = get (pid::dlyMix);
    fxp.revSize = get (pid::revSize);
    fxp.revMix = get (pid::revMix);

    // Voices, split at each MIDI event so notes start sample-accurately
    float* left = buffer.getWritePointer (0);
    float* right = buffer.getWritePointer (1);
    int cursor = 0;
    for (const auto meta : midi)
    {
        const int pos = juce::jlimit (cursor, numSamples, meta.samplePosition);
        render (left, cursor, pos - cursor);
        cursor = pos;
        handleMidi (meta.getMessage());
    }
    render (left, cursor, numSamples - cursor);

    std::copy (left, left + numSamples, right);
    fx.process (left, right, numSamples, fxp);

    const float gain = juce::Decibels::decibelsToGain (get (pid::volume));
    buffer.applyGainRamp (0, numSamples, lastGain, gain);
    lastGain = gain;
}

void OolongDecayProcessor::render (float* left, int start, int numSamples)
{
    constexpr int controlBlock = 16;   // LFO, sequencer, pitch and cutoff update every 16 samples
    while (numSamples > 0)
    {
        const int n = juce::jmin (controlBlock, numSamples);
        const double ppq = ppqStart + start * beatsPerSample;

        updateLfo (n, ppq);
        updateSequencer (n, ppq);
        mod.bendSemis = pitchBend * get (pid::bend);
        mod.vibratoSemis = get (pid::lfoPitch) + modWheel * 0.5f;

        float chunk[controlBlock] = {};
        for (auto& v : voices)
            v.render (chunk, n, sp, mod);
        std::copy (chunk, chunk + n, left + start);

        start += n;
        numSamples -= n;
    }
}

void OolongDecayProcessor::updateLfo (int numSamples, double ppq)
{
    const float previous = lfoPhase;
    const double beats = lfoDivBeats[juce::jlimit (0, 7, (int) get (pid::lfoDiv))];

    if (get (pid::lfoSync) > 0.5f)
    {
        if (hostPlaying)
            lfoPhase = (float) (ppq / beats - std::floor (ppq / beats));
        else
            lfoPhase += (float) (numSamples * beatsPerSample / beats);
    }
    else
    {
        lfoPhase += get (pid::lfoRate) * (float) numSamples / (float) sr;
    }
    lfoPhase -= std::floor (lfoPhase);

    if (lfoPhase < previous)   // new cycle: sample-and-hold picks a fresh random level
        lfoHold = lfoRandom.nextFloat() * 2.0f - 1.0f;

    switch ((int) get (pid::lfoWave))
    {
        case 0:  lfoValue = std::sin (juce::MathConstants<float>::twoPi * lfoPhase); break;
        case 1:  lfoValue = 1.0f - 4.0f * std::abs (lfoPhase - 0.5f); break;
        case 2:  lfoValue = 2.0f * lfoPhase - 1.0f; break;
        case 3:  lfoValue = lfoPhase < 0.5f ? 1.0f : -1.0f; break;
        default: lfoValue = lfoHold; break;
    }
    mod.lfo = lfoValue;
}

void OolongDecayProcessor::updateSequencer (int numSamples, double ppq)
{
    bool anyKeyDown = false;
    for (auto& v : voices)
        anyKeyDown = anyKeyDown || v.keyDown;

    if (get (pid::seqOn) < 0.5f || ! anyKeyDown)
    {
        if (get (pid::seqOn) < 0.5f)
            mod.seqTranspose = 0.0f;
        seqStep = -1;
        seqFreePpq = 0.0;
        seqStepUi.store (-1, std::memory_order_relaxed);
        return;
    }

    // Steps follow the song position while the host plays, otherwise they start from the first key
    const double beatsPerStep = seqDivBeats[juce::jlimit (0, 5, (int) get (pid::seqDiv))];
    const double pos = (hostPlaying ? ppq : seqFreePpq) / beatsPerStep;
    const int steps = juce::jlimit (1, numSeqSteps, (int) get (pid::seqSteps));
    const int index = (int) ((((juce::int64) std::floor (pos)) % steps + steps) % steps);
    const float phase = (float) (pos - std::floor (pos));
    seqFreePpq += numSamples * beatsPerSample;

    if (index != seqStep)
    {
        seqStep = index;
        seqGateOpen = true;
        mod.seqTranspose = get (pid::seq1 + index);
        for (auto& v : voices)
            if (v.keyDown)
                v.retrigger();
        seqStepUi.store (index, std::memory_order_relaxed);
    }
    else if (seqGateOpen && phase >= get (pid::seqGate) && get (pid::seqGate) < 0.99f)
    {
        seqGateOpen = false;
        for (auto& v : voices)
            if (v.keyDown)
                v.gateOff();
    }
}

//==============================================================================
// Notes

void OolongDecayProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())
        noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())
        noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())
        pitchBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isControllerOfType (1))
        modWheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isSustainPedalOn())
        sustainDown = true;
    else if (m.isSustainPedalOff())
    {
        sustainDown = false;
        for (int n = 0; n < 128; ++n)
            if (sustained[(size_t) n])
            {
                sustained[(size_t) n] = false;
                releaseNote (n);
            }
    }
    else if (m.isAllNotesOff() || m.isAllSoundOff())
        allNotesOff (m.isAllSoundOff());
}

void OolongDecayProcessor::heldRange (float& low, float& high, float& last) const
{
    low = 127.0f;
    high = 0.0f;
    for (int i = 0; i < heldCount; ++i)
    {
        low = juce::jmin (low, (float) held[(size_t) i]);
        high = juce::jmax (high, (float) held[(size_t) i]);
    }
    last = (float) held[(size_t) (heldCount - 1)];
}

void OolongDecayProcessor::noteOn (int note, float velocity)
{
    sustained[(size_t) note] = false;
    const bool firstKey = heldCount == 0;

    // Keep a press-order stack for last-note priority (mono) and low/high split (duo)
    for (int i = 0; i < heldCount; ++i)
        if (held[(size_t) i] == note)
        {
            std::copy (held.begin() + i + 1, held.begin() + heldCount, held.begin() + i);
            --heldCount;
            break;
        }
    held[(size_t) heldCount++] = note;

    if (firstKey && get (pid::seqOn) > 0.5f)
    {
        seqStep = -1;
        seqFreePpq = 0.0;
    }

    if (voiceMode == modePoly)
    {
        auto& v = pickVoice (note);
        v.start ((float) note, (float) note, velocity, true);
        v.note = note;
        v.keyDown = true;
        v.age = ++ageCounter;
        return;
    }

    // Mono: last note wins. Duo: osc 1 plays the lowest held key, osc 2 the highest.
    // Both are legato: envelopes only restart when no other key was down.
    float low, high, last;
    heldRange (low, high, last);
    auto& v = voices[0];
    if (voiceMode == modeMono)
        v.start (last, last, velocity, firstKey);
    else
        v.start (low, high, velocity, firstKey);
    v.note = note;
    v.keyDown = true;
}

void OolongDecayProcessor::noteOff (int note)
{
    if (sustainDown)
        sustained[(size_t) note] = true;
    else
        releaseNote (note);
}

void OolongDecayProcessor::releaseNote (int note)
{
    for (int i = 0; i < heldCount; ++i)
        if (held[(size_t) i] == note)
        {
            std::copy (held.begin() + i + 1, held.begin() + heldCount, held.begin() + i);
            --heldCount;
            break;
        }

    if (voiceMode == modePoly)
    {
        for (auto& v : voices)
            if (v.keyDown && v.note == note)
            {
                v.keyDown = false;
                v.gateOff();
            }
        return;
    }

    auto& v = voices[0];
    if (heldCount > 0)
    {
        float low, high, last;
        heldRange (low, high, last);
        if (voiceMode == modeMono)
            v.setTargets (last, last);
        else
            v.setTargets (low, high);
    }
    else if (v.keyDown)
    {
        v.keyDown = false;
        v.gateOff();
    }
}

void OolongDecayProcessor::allNotesOff (bool hard)
{
    heldCount = 0;
    sustained.fill (false);
    for (auto& v : voices)
    {
        if (hard)
            v.kill();
        else if (v.keyDown)
        {
            v.keyDown = false;
            v.gateOff();
        }
    }
}

Voice& OolongDecayProcessor::pickVoice (int note)
{
    // Same key again, then a silent voice, then the oldest released voice, then the oldest voice
    Voice* releasing = nullptr;
    Voice* oldest = nullptr;
    for (int i = 0; i < voiceCount; ++i)
    {
        auto& v = voices[(size_t) i];
        if (v.isActive() && v.note == note)
            return v;
    }
    for (int i = 0; i < voiceCount; ++i)
    {
        auto& v = voices[(size_t) i];
        if (! v.isActive())
            return v;
        if (! v.keyDown && (releasing == nullptr || v.age < releasing->age))
            releasing = &v;
        if (oldest == nullptr || v.age < oldest->age)
            oldest = &v;
    }
    return releasing != nullptr ? *releasing : *oldest;
}

//==============================================================================
// Presets and state

int OolongDecayProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String OolongDecayProcessor::getProgramName (int index)
{
    const auto& presets = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) presets.size()) ? juce::String (presets[(size_t) index].name) : juce::String();
}

void OolongDecayProcessor::setCurrentProgram (int index)
{
    if (juce::isPositiveAndBelow (index, getNumPrograms()))
        applyPreset (index);
}

int OolongDecayProcessor::applyPreset (int index)
{
    const auto& preset = factoryPresets()[(size_t) index];
    currentProgram = index;

    auto set = [] (juce::RangedAudioParameter* p, float normalised)
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (normalised);
        p->endChangeGesture();
    };

    for (int i = 0; i < pid::count; ++i)
        if (auto* p = apvts.getParameter (ids[i]))
            set (p, p->getDefaultValue());

    int missing = 0;
    for (const auto& value : preset.values)
    {
        if (auto* p = apvts.getParameter (value.id))
            set (p, p->convertTo0to1 (value.value));
        else
            ++missing;
    }
    jassert (missing == 0);
    return missing;
}

void OolongDecayProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void OolongDecayProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentProgram = juce::jlimit (0, getNumPrograms() - 1, (int) apvts.state.getProperty ("program", 0));
        }
}

juce::AudioProcessorEditor* OolongDecayProcessor::createEditor()
{
    return new OolongDecayEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new OolongDecayProcessor();
}
