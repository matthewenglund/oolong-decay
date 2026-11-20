// Offline stress test and CPU benchmark for the synth (no DAW needed).
// Plays random MIDI through every voice mode at several sample rates and block
// sizes while randomising parameters, checks the output stays finite, renders
// every factory preset, and measures CPU for a worst-case 16-voice patch.

#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include "../Source/Presets.h"
#include <chrono>

namespace
{
    struct FakePlayHead : juce::AudioPlayHead
    {
        double ppq = 0.0, bpm = 124.0;
        bool playing = true;

        juce::Optional<PositionInfo> getPosition() const override
        {
            PositionInfo info;
            info.setBpm (bpm);
            info.setIsPlaying (playing);
            info.setPpqPosition (ppq);
            return info;
        }
    };

    void setParam (OolongDecayProcessor& proc, const char* id, float plainValue)
    {
        auto* p = proc.apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
    }

    void randomiseParameters (OolongDecayProcessor& proc, juce::Random& rng)
    {
        for (auto* param : proc.getParameters())
            param->setValueNotifyingHost (rng.nextFloat());
    }

    struct RenderResult
    {
        bool finite = true;
        float peak = 0.0f;
    };

    // Render `seconds` of audio, calling `makeMidi` before each block
    template <typename MidiFn>
    RenderResult render (OolongDecayProcessor& proc, FakePlayHead& head, double sr, int block, double seconds, MidiFn&& makeMidi)
    {
        RenderResult result;
        juce::AudioBuffer<float> buffer (2, block);
        juce::MidiBuffer midi;
        const int total = (int) (sr * seconds);
        for (int done = 0; done < total && result.finite; done += block)
        {
            midi.clear();
            makeMidi (midi, done, block);
            proc.processBlock (buffer, midi);
            head.ppq += block * head.bpm / (60.0 * sr);

            for (int ch = 0; ch < 2 && result.finite; ++ch)
            {
                const float* d = buffer.getReadPointer (ch);
                for (int i = 0; i < block; ++i)
                {
                    if (! std::isfinite (d[i])) { result.finite = false; break; }
                    result.peak = juce::jmax (result.peak, std::abs (d[i]));
                }
            }
        }
        return result;
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    // `StressTest --snapshot out.png [scale]` renders the editor to an image instead of testing
    if ((argc == 3 || argc == 4) && juce::String (argv[1]) == "--snapshot")
    {
        OolongDecayProcessor proc;
        proc.apvts.state.setProperty ("uiScale", argc == 4 ? juce::String (argv[3]).getDoubleValue() : 1.0, nullptr);
        std::unique_ptr<juce::AudioProcessorEditor> editor (proc.createEditor());
        const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), true, 1.0f);
        juce::File out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]));
        out.deleteFile();
        juce::FileOutputStream stream (out);
        juce::PNGImageFormat().writeImageToStream (image, stream);
        std::printf ("Snapshot %dx%d\n", image.getWidth(), image.getHeight());
        return 0;
    }

    // `StressTest --demo dir` renders a short phrase through every preset to WAV files
    if (argc == 3 && juce::String (argv[1]) == "--demo")
    {
        const double sr = 48000.0;
        const int block = 256;
        auto dir = juce::File::getCurrentWorkingDirectory().getChildFile (argv[2]);
        dir.createDirectory();
        // C3 Eb3 G3 Bb3 as single notes, then held together (mono/duo modes play the line legato)
        const int notes[] = { 48, 51, 55, 58 };
        for (int i = 0; i < (int) factoryPresets().size(); ++i)
        {
            OolongDecayProcessor proc;
            FakePlayHead head;
            proc.setPlayHead (&head);
            proc.setPlayConfigDetails (0, 2, sr, block);
            proc.prepareToPlay (sr, block);
            proc.applyPreset (i);

            juce::AudioBuffer<float> all (2, (int) (sr * 7.0));
            juce::AudioBuffer<float> buffer (2, block);
            juce::MidiBuffer midi;
            const int beat = (int) (sr * 60.0 / head.bpm);
            for (int done = 0; done + block <= all.getNumSamples(); done += block)
            {
                midi.clear();
                for (int k = 0; k < 4; ++k)
                {
                    const int on = k * beat, off = k * beat + beat * 3 / 4;
                    if (on >= done && on < done + block) midi.addEvent (juce::MidiMessage::noteOn (1, notes[k], (juce::uint8) 100), on - done);
                    if (off >= done && off < done + block) midi.addEvent (juce::MidiMessage::noteOff (1, notes[k]), off - done);
                    const int chordOn = 4 * beat, chordOff = 8 * beat;
                    if (chordOn >= done && chordOn < done + block) midi.addEvent (juce::MidiMessage::noteOn (1, notes[k], (juce::uint8) 100), chordOn - done);
                    if (chordOff >= done && chordOff < done + block) midi.addEvent (juce::MidiMessage::noteOff (1, notes[k]), chordOff - done);
                }
                proc.processBlock (buffer, midi);
                head.ppq += block * head.bpm / (60.0 * sr);
                for (int ch = 0; ch < 2; ++ch)
                    all.copyFrom (ch, done, buffer, ch, 0, block);
            }

            auto file = dir.getChildFile (juce::String (i + 1).paddedLeft ('0', 2) + " " + factoryPresets()[(size_t) i].name + ".wav");
            file.deleteFile();
            juce::WavAudioFormat wav;
            std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream> (file);
            auto writer = wav.createWriterFor (stream, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24));
            writer->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
        }
        std::printf ("Wrote %d demos to %s\n", (int) factoryPresets().size(), dir.getFullPathName().toRawUTF8());
        return 0;
    }

    juce::Random rng (40);
    int failures = 0;
    float worstPeak = 0.0f;
    auto fail = [&] (const juce::String& what)
    {
        if (failures++ < 10)
            std::printf ("FAIL %s\n", what.toRawUTF8());
    };

    // 1. Random MIDI + random parameters in every voice mode, sample rate and block size
    const double rates[] = { 44100.0, 48000.0, 96000.0 };
    const int blockSizes[] = { 1, 17, 64, 512, 2048 };
    for (double sr : rates)
        for (int block : blockSizes)
            for (int mode = 0; mode < 3; ++mode)
            {
                OolongDecayProcessor proc;
                FakePlayHead head;
                head.playing = rng.nextBool();
                proc.setPlayHead (&head);
                proc.setPlayConfigDetails (0, 2, sr, block);
                proc.prepareToPlay (sr, block);
                randomiseParameters (proc, rng);
                setParam (proc, "mode", (float) mode);
                setParam (proc, "volume", 0.0f);

                const auto r = render (proc, head, sr, block, 3.0, [&] (juce::MidiBuffer& midi, int, int n)
                {
                    if (rng.nextInt (6) == 0)
                    {
                        const int note = 24 + rng.nextInt (84);
                        midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) (1 + rng.nextInt (127))), rng.nextInt (n));
                    }
                    if (rng.nextInt (6) == 0)
                        midi.addEvent (juce::MidiMessage::noteOff (1, 24 + rng.nextInt (84)), rng.nextInt (n));
                    if (rng.nextInt (20) == 0)
                        midi.addEvent (juce::MidiMessage::pitchWheel (1, rng.nextInt (16384)), 0);
                    if (rng.nextInt (30) == 0)
                        midi.addEvent (juce::MidiMessage::controllerEvent (1, 64, rng.nextBool() ? 127 : 0), 0);
                    if (rng.nextInt (30) == 0)
                        midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, rng.nextInt (128)), 0);
                    if (rng.nextInt (40) == 0)
                        randomiseParameters (proc, rng);   // includes mode and voice count changes mid-note
                });
                if (! r.finite)
                    fail ("non-finite output: sr=" + juce::String (sr) + " block=" + juce::String (block) + " mode=" + juce::String (mode));
                worstPeak = juce::jmax (worstPeak, r.peak);
            }

    // 2. Every factory preset: valid ids, makes sound, stays finite, held chord then release
    {
        const double sr = 48000.0;
        const int block = 256;
        std::printf ("Presets (C minor chord, 2 s held + 2 s release):\n");
        for (int i = 0; i < (int) factoryPresets().size(); ++i)
        {
            OolongDecayProcessor proc;
            FakePlayHead head;
            proc.setPlayHead (&head);
            proc.setPlayConfigDetails (0, 2, sr, block);
            proc.prepareToPlay (sr, block);
            if (proc.applyPreset (i) != 0)
                fail (juce::String ("preset has unknown parameter ids: ") + factoryPresets()[(size_t) i].name);

            const int notes[] = { 48, 51, 55 };
            const auto r = render (proc, head, sr, block, 4.0, [&] (juce::MidiBuffer& midi, int done, int)
            {
                if (done == 0)
                    for (int n : notes) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                if (done == (int) (sr * 2.0) / block * block)
                    for (int n : notes) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            });
            std::printf ("  %-16s peak %5.2f (%5.1f dBFS)\n", factoryPresets()[(size_t) i].name, r.peak, juce::Decibels::gainToDecibels (r.peak));
            if (! r.finite) fail (juce::String ("preset output not finite: ") + factoryPresets()[(size_t) i].name);
            if (r.peak < 0.01f) fail (juce::String ("preset is silent: ") + factoryPresets()[(size_t) i].name);
            worstPeak = juce::jmax (worstPeak, r.peak);
        }
    }

    // 3. Save/restore round trip
    {
        OolongDecayProcessor a, b;
        randomiseParameters (a, rng);
        juce::MemoryBlock state;
        a.getStateInformation (state);
        b.setStateInformation (state.getData(), (int) state.getSize());
        for (int i = 0; i < a.getParameters().size(); ++i)
            if (a.getParameters()[i]->getCurrentValueAsText() != b.getParameters()[i]->getCurrentValueAsText())
            {
                fail ("state restore mismatch on " + a.getParameters()[i]->getName (64));
                break;
            }
        std::printf ("Parameters: %d, all automatable: %s\n", a.getParameters().size(),
                     std::all_of (a.getParameters().begin(), a.getParameters().end(), [] (auto* p) { return p->isAutomatable(); }) ? "yes" : "NO");
    }

    // 4. CPU: worst case is 16 voices held with every effect on
    auto benchmark = [&] (const char* label, int presetIndex, int numNotes, bool allFx)
    {
        const double sr = 48000.0;
        const int block = 128;
        OolongDecayProcessor proc;
        FakePlayHead head;
        proc.setPlayHead (&head);
        proc.setPlayConfigDetails (0, 2, sr, block);
        proc.prepareToPlay (sr, block);
        proc.applyPreset (presetIndex);
        if (allFx)
        {
            setParam (proc, "voices", 16);
            setParam (proc, "aS", 1.0f);
            setParam (proc, "xmod", 0.3f);
            setParam (proc, "subLevel", 0.5f);
            setParam (proc, "noise", 0.2f);
            for (auto id : { "distMix", "phMix", "chMix", "dlyMix", "revMix" })
                setParam (proc, id, 0.5f);
        }

        const auto start = std::chrono::steady_clock::now();
        const double seconds = 20.0;
        render (proc, head, sr, block, seconds, [&] (juce::MidiBuffer& midi, int done, int)
        {
            if (done == 0)
                for (int n = 0; n < numNotes; ++n)
                    midi.addEvent (juce::MidiMessage::noteOn (1, 36 + n * 3, (juce::uint8) 100), 0);
        });
        const double took = std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count();
        std::printf ("CPU %-34s %.2f%% of one core\n", label, took / seconds * 100.0);
    };
    benchmark ("(16 voices, all effects on):", 0, 16, true);
    benchmark ("(Soft Pad, 8-note chord):", 11, 8, false);
    benchmark ("(Seq Bass, mono):", 7, 1, false);

    std::printf ("Peak output level seen: %.2f (%.1f dBFS)\n", worstPeak, juce::Decibels::gainToDecibels (worstPeak));
    std::printf (failures == 0 ? "ALL TESTS PASSED\n" : "%d FAILURE(S)\n", failures);
    return failures == 0 ? 0 : 1;
}
