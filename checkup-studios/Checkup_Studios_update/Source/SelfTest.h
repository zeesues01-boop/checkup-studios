// "--selftest [fl-files...]" checks the engine without needing an audio device.
#pragma once
#include "FlImport.h"

inline void demoSong (Engine& e)
{
    e.newDefaultProject();
    auto& synth = *e.addChannel ("cuBass", e.createPlug ("cu:cuBass"));
    auto& p = e.project.patterns[0];
    const int ids[] = { e.project.channels[0]->id, e.project.channels[1]->id, e.project.channels[2]->id };
    for (int s = 0; s < 16; ++s)
    {
        if (s % 4 == 0) p.notes[ids[0]].push_back ({ s * kStep, kStep, 60, 0.9f });
        if (s % 8 == 4) p.notes[ids[1]].push_back ({ s * kStep, kStep, 60, 0.7f });
        if (s % 2 == 0) p.notes[ids[2]].push_back ({ s * kStep, kStep, 60, s % 4 == 0 ? 0.5f : 0.8f });
    }
    const int keys[] = { 36, 36, 48, 39, 43, 46 }, at[] = { 0, 3, 6, 8, 11, 14 };
    for (int i = 0; i < 6; ++i) p.notes[synth.id].push_back ({ at[i] * kStep, kStep * 2, keys[i], 0.8f });
    synth.insert = 1;
    for (int i = 0; i < 8; ++i) e.project.clips.push_back ({ i < 4 ? 0 : 1, i * kBar, kBar, 0, {}, {} });
    e.project.inserts[0]->slots[0] = e.createPlug ("cu:cuEQ");
    auto* eq = static_cast<CuPlugin*> (e.project.inserts[0]->slots[0].proc.get());
    *eq->params[1] = 5.0f; *eq->params[3] = -4.0f; *eq->params[7] = 3.0f;
    e.project.inserts[1]->slots[0] = e.createPlug ("cu:cuDistortion");
    e.project.inserts[1]->slots[1] = e.createPlug ("cu:cuDelay");
}

inline int runSelfTest (const juce::StringArray& args)
{
    int failures = 0;
    auto check = [&failures] (bool ok, const juce::String& what)
    {
        std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl;
        if (! ok) ++failures;
    };
    auto finite = [] (const juce::AudioBuffer<float>& b)
    {
        for (int c = 0; c < b.getNumChannels(); ++c)
            for (int i = 0; i < b.getNumSamples(); ++i)
                if (! std::isfinite (b.getSample (c, i)) || std::abs (b.getSample (c, i)) > 20.0f) return false;
        return true;
    };

    juce::StringArray all = cuInstrumentNames();
    all.addArray (cuEffectNames());
    for (auto& name : all)
    {
        auto p = makeCu (name);
        const bool synth = p->acceptsMidi();
        juce::Random r (7);
        bool ok = true; float level = 0;
        for (double rate : { 44100.0, 96000.0 })
        {
            p->prepareToPlay (rate, 512);
            for (int blk = 0; blk < 100; ++blk)
            {
                juce::AudioBuffer<float> b (2, 512);
                juce::MidiBuffer m;
                for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) b.setSample (c, i, synth ? 0.0f : r.nextFloat() - 0.5f);
                if (synth && blk % 20 == 0) m.addEvent (juce::MidiMessage::noteOn (1, 48 + blk / 20, 0.8f), 10);
                p->processBlock (b, m);
                ok = ok && finite (b);
                level = juce::jmax (level, b.getMagnitude (0, 512));
            }
        }
        check (ok && level > 0.01f && name.startsWith ("cu"), name + " produces clean audio");
    }

    Engine e;
    demoSong (e);
    const auto dir = juce::File::createTempFile ("cutest");
    dir.createDirectory();
    for (bool song : { false, true })
    {
        e.songMode = song;
        const auto wav = dir.getChildFile (song ? "song.wav" : "pat.wav");
        check (e.exportWav (wav), "export WAV");
        auto a = loadAudio (wav);
        const double secs = (song ? 8 : 1) * 4 * 60.0 / 130.0 + 2.0;
        check (a != nullptr && finite (a->buf) && a->buf.getMagnitude (0, a->buf.getNumSamples()) > 0.1f
               && std::abs (a->buf.getNumSamples() / a->rate - secs) < 0.1, song ? "song render length and level" : "pattern render length and level");
    }
    const auto proj = dir.getChildFile ("t.cup");
    check (e.save (proj), "save project");
    Engine f;
    check (f.load (proj), "load project");
    check (f.project.channels.size() == 5 && f.project.clips.size() == 8 && f.project.inserts[1]->slots[1].proc != nullptr
           && f.project.patterns[0].notes == e.project.patterns[0].notes, "project survives a round trip");

    // recording: feed a tone into the input and check it lands on the playlist
    {
        demoSong (e);
        e.rate = 44100; e.inputChannels = 1; e.latencySamples = 100;
        juce::String error;
        check (e.startRecording (dir.getChildFile ("rec"), error), "start recording");
        std::vector<float> in (512), l (512), r (512);
        for (int i = 0; i < 512; ++i) in[(size_t) i] = 0.5f * std::sin (i * 0.05f);
        const float* ins[] = { in.data() };
        float* outs[] = { l.data(), r.data() };
        for (int i = 0; i < 200; ++i) e.audioDeviceIOCallbackWithContext (ins, 1, outs, 2, 512, {});
        const auto before = e.project.clips.size();
        e.stop();
        check (e.project.clips.size() == before + 1, "recording added to playlist");
        const auto& c = e.project.clips.back();
        check (c.audio != nullptr && c.audio->buf.getNumSamples() == 200 * 512 - 100 && std::abs (c.audio->buf.getMagnitude (0, 0, 4096) - 0.5f) < 0.01f
               && c.track == 1, "recorded audio is complete and on a free track");
        check (e.audition (juce::File (c.file)), "preview a sound");
        juce::AudioBuffer<float> b (2, 512);
        e.process (b);
        check (b.getMagnitude (0, 512) > 0.1f, "preview is audible");
    }

    // track mute silences the song
    {
        demoSong (e);
        e.songMode = true; e.rate = 44100;
        e.project.mutedTracks = 3;
        const auto wav = dir.getChildFile ("muted.wav");
        check (e.exportWav (wav), "export with muted tracks");
        auto a = loadAudio (wav);
        check (a != nullptr && a->buf.getMagnitude (0, a->buf.getNumSamples()) < 0.001f, "muted tracks are silent");
    }

    // per-track inputs: every record mode, with device inputs 2 and 3 switched on
    {
        std::vector<float> a (512), c (512), l (512), r (512);
        for (int i = 0; i < 512; ++i) { a[(size_t) i] = 0.4f * std::sin (i * 0.05f); c[(size_t) i] = 0.2f * std::sin (i * 0.11f); }
        const float* ins[] = { a.data(), c.data() };
        float* outs[] = { l.data(), r.data() };
        auto take = [&] (int mode, int monitor, int right, float& heard, int& channels, float& level)
        {
            e.newDefaultProject();
            e.rate = 44100; e.inputChannels = 2; e.latencySamples = 0;
            e.activeInputs.clear(); e.activeInputs.setBit (2); e.activeInputs.setBit (3);
            auto& t = *e.project.inserts[5];
            t.inL = 2; t.inR = right; t.armed = true; t.recMode = mode; t.monitorMode = monitor; t.vol = 0.4f;    // half level
            juce::String error;
            if (! e.startRecording (dir.getChildFile ("tracks"), error)) return false;
            heard = 0;
            for (int i = 0; i < 40; ++i) { e.audioDeviceIOCallbackWithContext (ins, 2, outs, 2, 512, {}); for (float v : l) heard = juce::jmax (heard, std::abs (v)); }
            e.stop();
            if (e.project.clips.size() != 1 || e.project.clips[0].audio == nullptr) return false;
            auto& buf = e.project.clips[0].audio->buf;
            channels = buf.getNumChannels(); level = buf.getMagnitude (0, 0, buf.getNumSamples());
            return true;
        };
        float heard = 0, level = 0; int channels = 0;
        for (int mode = 0; mode <= recPostTrack; ++mode)
        {
            const bool ok = take (mode, monOff, -1, heard, channels, level);
            const float want = mode >= recPostLevel ? 0.2f : 0.4f;
            check (ok && std::abs (level - want) < 0.01f && channels == (mode == recInput ? 1 : 2) && heard < 0.001f,
                   "record mode " + juce::String (mode) + " taps the right point, silent with monitoring off");
        }
        check (take (recInput, monArmed, 3, heard, channels, level) && channels == 2 && std::abs (heard - 0.2f) < 0.01f, "stereo input records and is heard when armed");
        e.activeInputs.clear(); e.inputChannels = 0;
        const auto saved = dir.getChildFile ("inputs.cup");
        e.project.inserts[5]->recMode = recPostEq;
        Engine g;
        check (e.save (saved) && g.load (saved) && g.project.inserts[5]->inL == 2 && g.project.inserts[5]->inR == 3 && g.project.inserts[5]->recMode == recPostEq, "input choices are saved");
    }

    // audio engine load: how much of real time it takes to compute the sound
    for (bool playing : { false, true })
    {
        demoSong (e);
        e.songMode = false; e.rate = 44100;
        if (playing) e.play();
        juce::AudioBuffer<float> b (2, 512);
        const int blocks = (int) (60.0 * 44100 / 512);
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < blocks; ++i) e.process (b);
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "  load " << (playing ? "playing: " : "stopped: ") << juce::String (ms / 600.0, 2) << "% of one core" << std::endl;
        e.stop();
    }

    for (auto& a : args)
    {
        if (! juce::File::isAbsolutePath (a)) continue;
        const juce::File file (a);
        juce::StringArray report;
        if (file.hasFileExtension ("flp"))
        {
            const bool ok = fl::importProject (e, file, report);
            std::cout << file.getFileName() << ": " << (ok ? "imported" : "rejected") << ", bpm " << e.project.bpm << ", channels " << e.project.channels.size()
                      << ", patterns " << e.project.patterns.size() << ", clips " << e.project.clips.size() << std::endl;
            int notes = 0;
            for (auto& p : e.project.patterns) for (auto& kv : p.notes) notes += (int) kv.second.size();
            std::cout << "  notes " << notes << std::endl;
            for (auto& line : report) std::cout << "  - " << line << std::endl;
        }
        else if (file.hasFileExtension ("vst3"))
        {
            e.newDefaultProject();
            e.songMode = false;
            e.host.addFile (file);
            check (e.host.list.getNumTypes() > 0, "VST3 detected: " + file.getFileName());
            for (auto& d : e.host.list.getTypes())
            {
                auto plug = e.createPlug ("vst3:" + d.createIdentifierString(), d.name);
                check (plug.proc != nullptr, "VST3 loads: " + d.name);
                if (plug.proc == nullptr) continue;
                e.project.inserts[0]->slots[0] = std::move (plug);
                e.pattern().notes[e.project.channels[0]->id].push_back ({ 0, kStep, 60, 0.9f });
                const auto wav = dir.getChildFile ("vst.wav");
                check (e.exportWav (wav), "render through VST3");
                auto a = loadAudio (wav);
                check (a != nullptr && finite (a->buf) && a->buf.getMagnitude (0, a->buf.getNumSamples()) > 0.01f, "VST3 passes audio");
                e.project.inserts[0]->slots[0] = Plug();
            }
        }
        else if (file.hasFileExtension ("fst"))
        {
            fl::FlPlugin p;
            const bool ok = fl::readPreset (file, p);
            std::cout << file.getFileName() << ": " << (ok ? p.display() : juce::String ("rejected")) << std::endl;
        }
    }
    dir.deleteRecursively();
    std::cout << (failures == 0 ? "ALL TESTS PASSED" : "TESTS FAILED: " + juce::String (failures)) << std::endl;
    return failures == 0 ? 0 : 1;
}
