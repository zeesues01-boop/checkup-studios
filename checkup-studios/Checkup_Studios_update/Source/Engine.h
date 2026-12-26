// Project model, sequencer, mixer, VST3 loading, save/load and export.
#pragma once
#include "Plugins.h"
#include <map>
#include <vector>

constexpr int kPPQ = 96, kStep = 24, kBar = 384, kInserts = 16, kSlots = 10;

struct Note
{
    int start = 0, len = kStep, key = 60; float vel = 0.8f;
    bool operator== (const Note& o) const { return start == o.start && len == o.len && key == o.key && std::abs (vel - o.vel) < 1.0e-4f; }
};

struct Plug
{
    juce::String id;                               // "cu:cuReverb" or "vst3:<identifier>"
    juce::String label;
    std::unique_ptr<juce::AudioProcessor> proc;    // null when the plugin is missing
    juce::MemoryBlock state;                       // kept so a missing plugin survives a re-save
    bool bypass = false;
};

struct Channel { int id = 0; juce::String name; Plug plug; float vol = 0.78f, pan = 0; bool mute = false; int insert = 0; };
struct Pattern { juce::String name; int bars = 1; std::map<int, std::vector<Note>> notes; };
struct SampleData { juce::AudioBuffer<float> buf; double rate = 44100; };
struct Clip { int track = 0, start = 0, len = kBar, pattern = 0; juce::String file; std::shared_ptr<SampleData> audio; };
// Where a take is tapped from, and when the input is played back.
enum RecMode { recInput, recInputAndMixer, recPostFx, recPostEq, recPostLevel, recPostTrack };
enum MonitorMode { monOff, monArmed, monOn };
struct Insert
{
    juce::String name; Plug slots[kSlots]; float vol = 0.8f, pan = 0; bool mute = false, solo = false; float peak[2] = {}; int quiet = 0;
    Plug eq;                                       // the track's own EQ, after the effect slots
    int inL = -1, inR = -1;                        // device input channels; -1 is (none), inR < 0 is mono
    int recMode = recInput, monitorMode = monArmed;
    bool armed = false;
    bool hears() const { return inL >= 0 && (monitorMode == monOn || (monitorMode == monArmed && armed)); }
};

struct Project
{
    double bpm = 130; float swing = 0;
    std::vector<std::unique_ptr<Channel>> channels;
    std::vector<Pattern> patterns;
    std::vector<Clip> clips;
    std::vector<std::unique_ptr<Insert>> inserts;   // 0 is the master
    int nextId = 1;
    juce::uint32 mutedTracks = 0;   // playlist tracks switched off

    Project()
    {
        patterns.push_back ({ "Pattern 1", 1, {} });
        ensureInserts (kInserts + 1);
    }
    void ensureInserts (int n)
    {
        while ((int) inserts.size() < n)
        {
            auto i = std::make_unique<Insert>();
            i->name = inserts.empty() ? juce::String ("Master") : "Insert " + juce::String ((int) inserts.size());
            inserts.push_back (std::move (i));
        }
    }
    Channel* find (int id) { for (auto& c : channels) if (c->id == id) return c.get(); return nullptr; }
    int songLength() const
    {
        int e = 0;
        for (auto& c : clips) e = juce::jmax (e, c.start + c.len);
        return ((e + kBar - 1) / kBar) * kBar;
    }
};

inline std::shared_ptr<SampleData> loadAudio (const juce::File& f)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples <= 0) return {};
    auto d = std::make_shared<SampleData>();
    const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 600));
    d->buf.setSize ((int) juce::jmin (2u, r->numChannels), n);
    d->rate = r->sampleRate;
    r->read (&d->buf, 0, n, 0, true, true);
    return d;
}

//==============================================================================
struct PluginHost
{
    juce::VST3PluginFormat format;
    juce::KnownPluginList list;
    juce::File dir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("CheckupStudios");
    juce::StringArray extraFolders;

    PluginHost()
    {
        dir.createDirectory();
        if (auto x = juce::parseXML (dir.getChildFile ("plugins.xml"))) list.recreateFromXml (*x);
        extraFolders.addLines (dir.getChildFile ("folders.txt").loadFileAsString());
        extraFolders.removeEmptyStrings();
    }
    void save()
    {
        if (auto x = list.createXml()) x->writeTo (dir.getChildFile ("plugins.xml"));
        dir.getChildFile ("folders.txt").replaceWithText (extraFolders.joinIntoString ("\n"));
    }
    juce::FileSearchPath searchPath()
    {
        auto p = format.getDefaultLocationsToSearch();
        for (auto& f : extraFolders) p.add (juce::File (f));
        return p;
    }
    void addFile (const juce::File& f)
    {
        juce::OwnedArray<juce::PluginDescription> found;
        list.scanAndAddFile (f.getFullPathName(), false, found, format);
        extraFolders.addIfNotAlreadyThere (f.getParentDirectory().getFullPathName());
        save();
    }
    bool findByName (const juce::String& name, juce::PluginDescription& out)
    {
        for (auto& d : list.getTypes())
            if (d.name.equalsIgnoreCase (name) || d.descriptiveName.equalsIgnoreCase (name)) { out = d; return true; }
        return false;
    }
    // Creates the processor described by p.id and restores p.state.
    bool instantiate (Plug& p, double rate, int block, juce::String& error)
    {
        std::unique_ptr<juce::AudioProcessor> made;
        if (p.id.startsWith ("cu:")) made = makeCu (p.id.substring (3));
        else if (p.id.startsWith ("vst3:"))
        {
            if (auto d = list.getTypeForIdentifierString (p.id.substring (5)))
            {
                juce::AudioPluginFormatManager fm;
                fm.addFormat (new juce::VST3PluginFormat());
                made = fm.createPluginInstance (*d, rate, block, error);
            }
            else error = "Plugin not found: " + p.label;
        }
        if (made == nullptr) return false;
        made->enableAllBuses();
        made->setRateAndBufferSizeDetails (rate, block);
        made->prepareToPlay (rate, block);
        if (p.state.getSize() > 0) made->setStateInformation (p.state.getData(), (int) p.state.getSize());
        if (p.label.isEmpty()) p.label = made->getName();
        p.proc = std::move (made);
        return true;
    }
};

//==============================================================================
class Engine : public juce::AudioIODeviceCallback, public juce::AudioPlayHead
{
public:
    static constexpr int kMaxBlock = 4096;
    Project project;
    PluginHost host;
    juce::CriticalSection lock;
    std::atomic<bool> playing { false };
    bool songMode = false;
    int currentPattern = 0;
    double position = 0;    // ticks
    double rate = 44100;

    Pattern& pattern() { currentPattern = juce::jlimit (0, (int) project.patterns.size() - 1, currentPattern); return project.patterns[(size_t) currentPattern]; }

    Plug createPlug (const juce::String& id, const juce::String& label = {}, const juce::MemoryBlock& state = {})
    {
        Plug p; p.id = id; p.label = label.isNotEmpty() ? label : id.fromFirstOccurrenceOf (":", false, false); p.state = state;
        juce::String err;
        if (host.instantiate (p, rate, kMaxBlock, err)) p.proc->setPlayHead (this);
        return p;
    }
    Channel* addChannel (const juce::String& name, Plug plug)
    {
        auto c = std::make_unique<Channel>();
        c->name = name; c->plug = std::move (plug);
        const juce::ScopedLock sl (lock);
        c->id = project.nextId++;
        project.channels.push_back (std::move (c));
        return project.channels.back().get();
    }
    void newDefaultProject()
    {
        stop();
        Project p;
        { const juce::ScopedLock sl (lock); project = std::move (p); currentPattern = 0; position = 0; }
        const char* names[] = { "Kick", "Clap", "Hat", "Snare" };
        const float snd[] = { 1, 4, 3, 2 };
        for (int i = 0; i < 4; ++i)
        {
            auto plug = createPlug ("cu:cuSampler");
            *static_cast<CuSampler*> (plug.proc.get())->params[0] = snd[i];
            addChannel (names[i], std::move (plug));
        }
    }

    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i;
        i.setBpm (project.bpm);
        i.setPpqPosition (position / kPPQ);
        i.setIsPlaying (playing.load());
        i.setTimeSignature (TimeSignature { 4, 4 });
        return i;
    }

    void play()  { playing = true; }

    //========================================================================== recording
    std::atomic<bool> recording { false };
    int inputChannels = 0, latencySamples = 0;   // filled in by the audio device
    bool recordStereo = false, monitor = false;
    int recordStart = 0;

    juce::BigInteger activeInputs;    // which device inputs the callback is given
    // Position of a device input among the callback's channels, or -1 when it is switched off.
    int callbackChannel (int deviceChannel) const
    {
        if (deviceChannel < 0 || ! activeInputs[deviceChannel]) return -1;
        int index = 0;
        for (int i = 0; i < deviceChannel; ++i) index += activeInputs[i] ? 1 : 0;
        return index;
    }
    // Armed mixer tracks each record their own input; with none armed, the first input is recorded.
    bool startRecording (const juce::File& folder, juce::String& error)
    {
        if (recording) return true;
        if (inputChannels <= 0) { error = "No input is switched on. Open Options > Audio interface and tick an input."; return false; }
        folder.createDirectory();
        std::vector<std::unique_ptr<Take>> made;
        auto open = [&] (int insert, const juce::String& title, int mode, bool stereo) -> bool
        {
            auto t = std::make_unique<Take>();
            t->insert = insert; t->mode = mode; t->channels = stereo ? 2 : 1; t->skip = latencySamples;
            t->file = folder.getNonexistentChildFile (juce::File::createLegalFileName (title + " " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H-%M-%S")), ".wav", false);
            std::unique_ptr<juce::FileOutputStream> os (t->file.createOutputStream());
            if (os == nullptr) { error = "Could not create " + t->file.getFullPathName(); return false; }
            std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (os.get(), rate, (unsigned int) t->channels, 24, {}, 0));
            if (w == nullptr) { error = "This sample rate cannot be written to WAV."; return false; }
            os.release();
            if (! recordThread.isThreadRunning()) recordThread.startThread();
            t->writer = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (w.release(), recordThread, 1 << 18);
            made.push_back (std::move (t));
            return true;
        };
        for (int i = 0; i < (int) project.inserts.size(); ++i)
        {
            auto& in = *project.inserts[(size_t) i];
            if (! in.armed || in.inL < 0) continue;
            if (callbackChannel (in.inL) < 0) { error = "The input chosen on " + in.name + " is not available. Pick it again in the mixer."; return false; }
            if (! open (i, in.name, in.recMode, in.inR >= 0 || in.recMode != recInput)) return false;
        }
        if (made.empty())
        {
            if (inputChannels <= 0) { error = "No input is switched on. Pick an input on a mixer track, or open Options > Audio interface."; return false; }
            if (! open (-1, "Recording", recInput, recordStereo && inputChannels > 1)) return false;
        }
        { const juce::ScopedLock sw (writerLock); takes = std::move (made); }
        const juce::ScopedLock sl (lock);
        songMode = true;
        recordStart = (int) position;
        recording = true;
        playing = true;
        return true;
    }
    // Finishes the WAV files and puts each on the first free playlist track.
    void stopRecording()
    {
        if (! recording.exchange (false)) return;
        std::vector<std::unique_ptr<Take>> done;
        { const juce::ScopedLock sw (writerLock); done = std::move (takes); takes.clear(); }
        for (auto& t : done)
        {
            t->writer.reset();    // flushes to disk
            auto audio = loadAudio (t->file);
            if (audio == nullptr) { t->file.deleteFile(); continue; }
            const int len = juce::jmax (1, (int) (audio->buf.getNumSamples() / audio->rate * project.bpm / 60.0 * kPPQ));
            const juce::ScopedLock sl (lock);
            int track = 0;
            auto busy = [&] (int n) { for (auto& c : project.clips) if (c.track == n && c.start < recordStart + len && recordStart < c.start + c.len) return true; return false; };
            while (track < 31 && busy (track)) ++track;
            project.clips.push_back ({ track, recordStart, len, 0, t->file.getFullPathName(), audio });
        }
    }

    // Plays a sound from the Files tab without adding it to the project.
    bool audition (const juce::File& f)
    {
        if (! auditioner.loadFile (f)) return false;
        auditionPending = true;
        return true;
    }

    void stop()
    {
        stopRecording();
        const juce::ScopedLock sl (lock);
        playing = false; position = 0; active.clear(); panic = true;
    }
    void seek (double t) { const juce::ScopedLock sl (lock); position = juce::jmax (0.0, t); active.clear(); panic = true; }
    void preview (int channelId, int key)
    {
        const juce::ScopedLock sl (lock);
        pending.push_back ({ channelId, key, 0.8f });
        active.push_back ({ channelId, key, (int) (rate * 0.3), true });
    }

    void audioDeviceAboutToStart (juce::AudioIODevice* d) override
    {
        const juce::ScopedLock sl (lock);
        stopRecording();
        rate = d->getCurrentSampleRate();
        activeInputs = d->getActiveInputChannels();
        inputChannels = activeInputs.countNumberOfSetBits();
        latencySamples = juce::jmax (0, d->getInputLatencyInSamples() + d->getOutputLatencyInSamples());
        prepareAll (false);
    }
    void audioDeviceStopped() override { stopRecording(); inputChannels = 0; activeInputs.clear(); }
    void audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                           const juce::AudioIODeviceCallbackContext&) override
    {
        juce::ScopedNoDenormals nd;
        for (int done = 0; done < n;)
        {
            const int now = juce::jmin (n - done, 1024);
            juce::AudioBuffer<float> mix (2, now);
            process (mix, in, numIn, done);
            if (numIn > 0 && in[0] != nullptr)
            {
                // the simple path, used when no mixer track has an input of its own
                const float* left = in[0] + done;
                const float* right = numIn > 1 && in[1] != nullptr ? in[1] + done : left;
                if (recording) capture (-1, recInput, left, right, now);
                bool routed = false;
                for (auto& i : project.inserts) routed = routed || i->inL >= 0;
                if (monitor && ! routed) { mix.addFrom (0, 0, left, now); mix.addFrom (1, 0, recordStereo ? right : left, now); }
            }
            for (int ch = 0; ch < numOut; ++ch)
                if (out[ch] != nullptr) juce::FloatVectorOperations::copy (out[ch] + done, mix.getReadPointer (ch % 2), now);
            done += now;
        }
    }

    void process (juce::AudioBuffer<float>& out, const float* const* in = nullptr, int numIn = 0, int inOffset = 0)
    {
        const juce::ScopedLock sl (lock);
        const int n = out.getNumSamples();
        out.clear();
        auto& pr = project;
        const double tps = pr.bpm * kPPQ / 60.0 / rate;
        for (auto& m : midi) m.second.clear();

        if (panic) { for (auto& c : pr.channels) midi[c->id].addEvent (juce::MidiMessage::allNotesOff (1), 0); panic = false; }
        for (auto& p : pending) midi[p.ch].addEvent (juce::MidiMessage::noteOn (1, p.key, p.vel), 0);
        pending.clear();

        // note-offs (lengths are counted in samples)
        for (auto it = active.begin(); it != active.end();)
        {
            if (it->remaining < n)
            {
                midi[it->ch].addEvent (juce::MidiMessage::noteOff (1, it->key), juce::jmax (0, it->remaining));
                it = active.erase (it);
            }
            else { it->remaining -= n; ++it; }
        }

        bus.resize (pr.inserts.size());
        for (auto& b : bus) { b.setSize (2, n, false, false, true); b.clear(); }
        fed.assign (pr.inserts.size(), 0);

        const int loopLen = recording ? 0x3fffffff : songMode ? pr.songLength() : pattern().bars * kBar;   // no looping while recording
        if (playing && loopLen <= 0) playing = false;
        if (playing)
        {
            if (position >= loopLen) position = std::fmod (position, (double) loopLen);
            double remaining = n * tps; int offset = 0;
            while (remaining > 1e-9)
            {
                const double from = position, to = juce::jmin (from + remaining, (double) loopLen);
                schedule (from, to, offset, n, tps, midi);
                mixAudioClips (from, to, offset, n, tps, bus);
                remaining -= to - from;
                offset = juce::jmin (n - 1, offset + (int) std::ceil ((to - from) / tps));
                position = to >= loopLen ? 0.0 : to;
            }
        }

        for (auto& c : pr.channels)
        {
            if (c->plug.proc == nullptr) continue;
            auto& events = midi[c->id];
            if (events.isEmpty())    // silent built-in instruments cost nothing
                if (auto* cu = dynamic_cast<CuPlugin*> (c->plug.proc.get())) if (cu->isIdle()) continue;
            tmp.setSize (2, n, false, false, true); tmp.clear();
            run (c->plug, tmp, events);
            if (c->mute) continue;
            const auto target = (size_t) juce::jlimit (0, (int) bus.size() - 1, c->insert);
            fed[target] = 1;
            auto& dest = bus[target];
            dest.addFrom (0, 0, tmp, 0, 0, n, c->vol * juce::jmin (1.0f, 1 - c->pan));
            dest.addFrom (1, 0, tmp, 1, 0, n, c->vol * juce::jmin (1.0f, 1 + c->pan));
        }

        bool anySolo = false;
        for (size_t i = 1; i < pr.inserts.size(); ++i) anySolo |= pr.inserts[i]->solo;
        for (size_t k = 1; k <= pr.inserts.size(); ++k)      // every insert, then the master (0)
        {
            const size_t i = k % pr.inserts.size();
            auto& ins = *pr.inserts[i];
            auto& b = bus[i];
            if (i == 0) for (int ch = 0; ch < 2 && ! fed[0]; ++ch) fed[0] = b.getMagnitude (ch, 0, n) > 0.0f;   // audio clips
            // this track's own input
            const float *inL = nullptr, *inR = nullptr;
            const int a = callbackChannel (ins.inL), c = callbackChannel (ins.inR);
            if (a >= 0 && a < numIn && in[a] != nullptr)
            {
                inL = in[a] + inOffset;
                inR = c >= 0 && c < numIn && in[c] != nullptr ? in[c] + inOffset : inL;
            }
            const bool taping = inL != nullptr && recording && ins.armed;
            const bool through = inL != nullptr && (ins.hears() || (taping && ins.recMode >= recPostFx));
            const bool audible = ! (through && ! ins.hears());    // recording the effects without monitoring
            if (taping && ins.recMode == recInput) capture ((int) i, recInput, inL, inR, n);
            if (taping && ins.recMode == recInputAndMixer)
            {
                juce::AudioBuffer<float> both (2, n);
                both.copyFrom (0, 0, b, 0, 0, n); both.copyFrom (1, 0, b, 1, 0, n);
                both.addFrom (0, 0, inL, n); both.addFrom (1, 0, inR, n);
                capture ((int) i, recInputAndMixer, both.getReadPointer (0), both.getReadPointer (1), n);
            }
            if (through) { b.addFrom (0, 0, inL, n); b.addFrom (1, 0, inR, n); fed[i] = 1; }
            auto tap = [&] (int mode) { if (taping && ins.recMode == mode) capture ((int) i, mode, b.getReadPointer (0), b.getReadPointer (1), n); };

            bool active = false, onlyBuiltIn = true;
            auto uses = [&] (const Plug& s) { if (s.proc != nullptr && ! s.bypass) { active = true; onlyBuiltIn = onlyBuiltIn && dynamic_cast<CuPlugin*> (s.proc.get()) != nullptr; } };
            for (auto& s : ins.slots) uses (s);
            uses (ins.eq);
            // Skip an insert with no input once its effect tails have died away. VST3s may make sound on their own.
            if (! fed[i] && (! active || (onlyBuiltIn && ins.quiet > (int) (rate * 4))))
            {
                for (auto& level : ins.peak) level = level < 0.001f ? 0.0f : level * 0.85f;
            }
            else
            {
                for (auto& s : ins.slots) if (s.proc != nullptr && ! s.bypass) run (s, b, none);
                tap (recPostFx);
                if (ins.eq.proc != nullptr && ! ins.eq.bypass) run (ins.eq, b, none);
                tap (recPostEq);
                const bool quietNow = ! fed[i] && b.getMagnitude (0, 0, n) < 1.0e-5f && b.getMagnitude (1, 0, n) < 1.0e-5f;
                ins.quiet = quietNow ? juce::jmin (ins.quiet + n, 1 << 28) : 0;
                b.applyGain (0, 0, n, ins.vol * 1.25f * juce::jmin (1.0f, 1 - ins.pan));
                b.applyGain (1, 0, n, ins.vol * 1.25f * juce::jmin (1.0f, 1 + ins.pan));
                tap (recPostLevel);
                if (ins.mute || (i != 0 && anySolo && ! ins.solo)) b.clear();
                tap (recPostTrack);
                if (! audible) b.clear();
                for (int ch = 0; ch < 2; ++ch) ins.peak[ch] = juce::jmax (b.getMagnitude (ch, 0, n), ins.peak[ch] * 0.85f);
                if (i != 0) { for (int ch = 0; ch < 2; ++ch) bus[0].addFrom (ch, 0, b, ch, 0, n); fed[0] = 1; }
            }
            // an armed track shows its input level even when it is not being heard
            if (inL != nullptr && ins.armed && ! through)
            {
                ins.peak[0] = juce::jmax (ins.peak[0], juce::FloatVectorOperations::findMaximum (inL, n));
                ins.peak[1] = juce::jmax (ins.peak[1], juce::FloatVectorOperations::findMaximum (inR, n));
            }
        }
        if (auditionPending.exchange (false)) audMidi.addEvent (juce::MidiMessage::noteOn (1, 60, 0.9f), 0);
        if (! audMidi.isEmpty() || ! auditioner.isIdle())
        {
            tmp.setSize (2, n, false, false, true);
            auditioner.processBlock (tmp, audMidi);
            audMidi.clear();
            for (int ch = 0; ch < 2; ++ch) bus[0].addFrom (ch, 0, tmp, ch, 0, n);
        }
        for (int ch = 0; ch < 2; ++ch)
        {
            out.copyFrom (ch, 0, bus[0], ch, 0, n);
            juce::FloatVectorOperations::clip (out.getWritePointer (ch), out.getReadPointer (ch), -1.0f, 1.0f, n);
        }
    }

    // Offline render: the whole song in song mode, otherwise the current pattern once.
    bool exportWav (const juce::File& file)
    {
        stopRecording();
        const juce::ScopedLock sl (lock);
        const int len = songMode ? project.songLength() : pattern().bars * kBar;
        if (len <= 0) return false;
        file.deleteFile();
        std::unique_ptr<juce::FileOutputStream> os (file.createOutputStream());
        if (os == nullptr) return false;
        std::unique_ptr<juce::AudioFormatWriter> w (juce::WavAudioFormat().createWriterFor (os.get(), rate, 2, 24, {}, 0));
        if (w == nullptr) return false;
        os.release();
        prepareAll (true);
        position = 0; active.clear(); pending.clear(); playing = true;
        const double tps = project.bpm * kPPQ / 60.0 / rate;
        juce::int64 body = (juce::int64) (len / tps), total = body + (juce::int64) (rate * 2);
        for (juce::int64 done = 0; done < total;)
        {
            if (done >= body) playing = false;
            const int now = (int) juce::jmin<juce::int64> (512, (done < body ? body : total) - done);
            juce::AudioBuffer<float> b (2, now);
            process (b);
            w->writeFromAudioSampleBuffer (b, 0, now);
            done += now;
        }
        playing = false; position = 0; active.clear(); panic = true;
        prepareAll (false);
        return true;
    }

    //========================================================================== save / load
    static void writePlug (juce::XmlElement& x, const Plug& p)
    {
        if (p.id.isEmpty()) return;
        juce::MemoryBlock m (p.state);
        if (p.proc != nullptr) { m.reset(); p.proc->getStateInformation (m); }
        x.setAttribute ("plugin", p.id);
        x.setAttribute ("label", p.label);
        x.setAttribute ("state", m.toBase64Encoding());
        x.setAttribute ("bypass", p.bypass);
    }
    Plug readPlug (const juce::XmlElement& x)
    {
        if (! x.hasAttribute ("plugin")) return {};
        juce::MemoryBlock m; m.fromBase64Encoding (x.getStringAttribute ("state"));
        auto p = createPlug (x.getStringAttribute ("plugin"), x.getStringAttribute ("label"), m);
        p.bypass = x.getBoolAttribute ("bypass");
        return p;
    }
    bool save (const juce::File& file)
    {
        const juce::ScopedLock sl (lock);
        juce::XmlElement root ("checkup");
        root.setAttribute ("bpm", project.bpm);
        root.setAttribute ("swing", (double) project.swing);
        root.setAttribute ("mutedTracks", juce::String (project.mutedTracks));
        for (auto& c : project.channels)
        {
            auto* e = root.createNewChildElement ("channel");
            e->setAttribute ("id", c->id); e->setAttribute ("name", c->name);
            e->setAttribute ("vol", (double) c->vol); e->setAttribute ("pan", (double) c->pan);
            e->setAttribute ("mute", c->mute); e->setAttribute ("insert", c->insert);
            writePlug (*e, c->plug);
        }
        for (auto& p : project.patterns)
        {
            auto* e = root.createNewChildElement ("pattern");
            e->setAttribute ("name", p.name); e->setAttribute ("bars", p.bars);
            for (auto& kv : p.notes)
                for (auto& nt : kv.second)
                {
                    auto* ne = e->createNewChildElement ("n");
                    ne->setAttribute ("c", kv.first); ne->setAttribute ("s", nt.start); ne->setAttribute ("l", nt.len);
                    ne->setAttribute ("k", nt.key); ne->setAttribute ("v", (double) nt.vel);
                }
        }
        for (auto& c : project.clips)
        {
            auto* e = root.createNewChildElement ("clip");
            e->setAttribute ("track", c.track); e->setAttribute ("start", c.start); e->setAttribute ("len", c.len);
            e->setAttribute ("pattern", c.pattern); e->setAttribute ("file", c.file);
        }
        for (size_t i = 0; i < project.inserts.size(); ++i)
        {
            auto& in = *project.inserts[i];
            auto* e = root.createNewChildElement ("insert");
            e->setAttribute ("name", in.name); e->setAttribute ("vol", (double) in.vol); e->setAttribute ("pan", (double) in.pan);
            e->setAttribute ("mute", in.mute); e->setAttribute ("solo", in.solo);
            e->setAttribute ("inL", in.inL); e->setAttribute ("inR", in.inR); e->setAttribute ("rec", in.recMode);
            e->setAttribute ("monitor", in.monitorMode); e->setAttribute ("armed", in.armed);
            if (in.eq.id.isNotEmpty()) writePlug (*e->createNewChildElement ("eq"), in.eq);
            for (int s = 0; s < kSlots; ++s)
                if (in.slots[s].id.isNotEmpty()) { auto* se = e->createNewChildElement ("slot"); se->setAttribute ("index", s); writePlug (*se, in.slots[s]); }
        }
        return root.writeTo (file);
    }
    bool load (const juce::File& file)
    {
        auto root = juce::parseXML (file);
        if (root == nullptr || ! root->hasTagName ("checkup")) return false;
        stop();
        Project p;
        p.patterns.clear();
        p.bpm = juce::jlimit (20.0, 400.0, root->getDoubleAttribute ("bpm", 130));
        p.swing = (float) root->getDoubleAttribute ("swing");
        p.mutedTracks = (juce::uint32) root->getStringAttribute ("mutedTracks").getLargeIntValue();
        size_t insertIndex = 0;
        for (auto* e : root->getChildIterator())
        {
            if (e->hasTagName ("channel"))
            {
                auto c = std::make_unique<Channel>();
                c->id = e->getIntAttribute ("id"); c->name = e->getStringAttribute ("name");
                c->vol = (float) e->getDoubleAttribute ("vol"); c->pan = (float) e->getDoubleAttribute ("pan");
                c->mute = e->getBoolAttribute ("mute"); c->insert = e->getIntAttribute ("insert");
                c->plug = readPlug (*e);
                p.nextId = juce::jmax (p.nextId, c->id + 1);
                p.channels.push_back (std::move (c));
            }
            else if (e->hasTagName ("pattern"))
            {
                Pattern pt; pt.name = e->getStringAttribute ("name"); pt.bars = juce::jlimit (1, 999, e->getIntAttribute ("bars", 1));
                for (auto* ne : e->getChildIterator())
                    pt.notes[ne->getIntAttribute ("c")].push_back ({ ne->getIntAttribute ("s"), ne->getIntAttribute ("l"), ne->getIntAttribute ("k"), (float) ne->getDoubleAttribute ("v") });
                p.patterns.push_back (std::move (pt));
            }
            else if (e->hasTagName ("clip"))
            {
                Clip c { juce::jlimit (0, 31, e->getIntAttribute ("track")), e->getIntAttribute ("start"), e->getIntAttribute ("len"), e->getIntAttribute ("pattern"), e->getStringAttribute ("file"), {} };
                if (juce::File::isAbsolutePath (c.file)) c.audio = loadAudio (juce::File (c.file));
                p.clips.push_back (c);
            }
            else if (e->hasTagName ("insert"))
            {
                p.ensureInserts ((int) insertIndex + 1);
                auto& in = *p.inserts[insertIndex++];
                in.name = e->getStringAttribute ("name");
                in.vol = (float) e->getDoubleAttribute ("vol"); in.pan = (float) e->getDoubleAttribute ("pan");
                in.mute = e->getBoolAttribute ("mute"); in.solo = e->getBoolAttribute ("solo");
                in.inL = e->getIntAttribute ("inL", -1); in.inR = e->getIntAttribute ("inR", -1);
                in.recMode = juce::jlimit (0, (int) recPostTrack, e->getIntAttribute ("rec"));
                in.monitorMode = juce::jlimit (0, (int) monOn, e->getIntAttribute ("monitor", monArmed));
                in.armed = e->getBoolAttribute ("armed");
                for (auto* se : e->getChildIterator())
                {
                    if (se->hasTagName ("eq")) { in.eq = readPlug (*se); continue; }
                    const int s = se->getIntAttribute ("index");
                    if (s >= 0 && s < kSlots) in.slots[s] = readPlug (*se);
                }
            }
        }
        if (p.patterns.empty()) p.patterns.push_back ({ "Pattern 1", 1, {} });
        const juce::ScopedLock sl (lock);
        project = std::move (p); currentPattern = 0;
        return true;
    }

private:
    struct Take { int insert = -1, mode = recInput, channels = 1, skip = 0; juce::File file; std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> writer; };
    struct Pending { int ch, key; float vel; };
    struct Active { int ch, key, remaining; bool preview; };
    std::vector<Pending> pending;
    std::vector<Active> active;
    bool panic = false;
    juce::AudioBuffer<float> scratch, tmp;
    std::vector<juce::AudioBuffer<float>> bus;
    std::vector<char> fed;
    std::map<int, juce::MidiBuffer> midi;
    juce::MidiBuffer none, audMidi;
    CuSampler auditioner { 0 };
    std::atomic<bool> auditionPending { false };
    juce::TimeSliceThread recordThread { "recorder" };
    juce::CriticalSection writerLock;
    std::vector<std::unique_ptr<Take>> takes;

    void capture (int insert, int mode, const float* left, const float* right, int n)
    {
        const juce::ScopedLock sw (writerLock);
        for (auto& t : takes)
        {
            if (t->insert != insert || t->mode != mode) continue;
            const int drop = juce::jmin (t->skip, n);    // lines the take up with what was heard
            t->skip -= drop;
            if (n == drop) continue;
            const float* chans[2] = { left + drop, (t->channels > 1 ? right : left) + drop };
            t->writer->write (chans, n - drop);
        }
    }

    void prepareAll (bool offline)
    {
        auto prep = [&] (Plug& p)
        {
            if (p.proc == nullptr) return;
            p.proc->releaseResources();
            p.proc->setNonRealtime (offline);
            p.proc->setRateAndBufferSizeDetails (rate, kMaxBlock);
            p.proc->prepareToPlay (rate, kMaxBlock);
        };
        auditioner.prepareToPlay (rate, kMaxBlock);
        for (auto& c : project.channels) prep (c->plug);
        for (auto& i : project.inserts) { for (auto& s : i->slots) prep (s); prep (i->eq); }
    }
    void run (Plug& p, juce::AudioBuffer<float>& stereo, juce::MidiBuffer& midi)
    {
        auto& proc = *p.proc;
        const int n = stereo.getNumSamples();
        const int chans = juce::jmax (2, proc.getTotalNumInputChannels(), proc.getTotalNumOutputChannels());
        scratch.setSize (chans, n, false, false, true);
        scratch.clear();
        for (int ch = 0; ch < 2; ++ch) scratch.copyFrom (ch, 0, stereo, ch, 0, n);
        proc.processBlock (scratch, midi);
        const bool mono = proc.getTotalNumOutputChannels() == 1;
        for (int ch = 0; ch < 2; ++ch) stereo.copyFrom (ch, 0, scratch, mono ? 0 : ch, 0, n);
    }
    void notesIn (const std::vector<Note>& notes, int ch, double from, double to, double shift, double limit,
                  int offset, int n, double tps, std::map<int, juce::MidiBuffer>& midi)
    {
        for (auto& nt : notes)
        {
            double at = nt.start;
            if ((nt.start / kStep) % 2 == 1) at += project.swing * kStep * 0.5;
            at += shift;
            if (at < from || at >= to || at >= limit) continue;
            const int s = juce::jlimit (0, n - 1, offset + (int) ((at - from) / tps));
            midi[ch].addEvent (juce::MidiMessage::noteOn (1, nt.key, juce::jlimit (0.01f, 1.0f, nt.vel)), s);
            const int length = juce::jmax (1, (int) (juce::jmin ((double) nt.len, limit - at) / tps));
            // retrigger: end an identical note that is still sounding first
            for (auto it = active.begin(); it != active.end();)
                if (it->ch == ch && it->key == nt.key) { midi[ch].addEvent (juce::MidiMessage::noteOff (1, nt.key), juce::jmax (0, s - 1)); it = active.erase (it); }
                else ++it;
            if (s + length < n) midi[ch].addEvent (juce::MidiMessage::noteOff (1, nt.key), s + length);
            else active.push_back ({ ch, nt.key, s + length - n, false });
        }
    }
    void schedule (double from, double to, int offset, int n, double tps, std::map<int, juce::MidiBuffer>& midi)
    {
        if (! songMode)
        {
            for (auto& kv : pattern().notes) notesIn (kv.second, kv.first, from, to, 0, pattern().bars * kBar, offset, n, tps, midi);
            return;
        }
        for (auto& c : project.clips)
        {
            if ((project.mutedTracks & (1u << c.track)) != 0) continue;
            if (c.file.isNotEmpty() || c.pattern < 0 || c.pattern >= (int) project.patterns.size()) continue;
            if (to <= c.start || from >= c.start + c.len) continue;
            auto& pt = project.patterns[(size_t) c.pattern];
            const int plen = pt.bars * kBar;
            for (int rep = 0; rep * plen < c.len; ++rep)
                for (auto& kv : pt.notes)
                    notesIn (kv.second, kv.first, from, to, c.start + rep * plen, juce::jmin (c.start + c.len, c.start + (rep + 1) * plen), offset, n, tps, midi);
        }
    }
    void mixAudioClips (double from, double to, int offset, int n, double tps, std::vector<juce::AudioBuffer<float>>& bus)
    {
        if (! songMode) return;
        for (auto& c : project.clips)
        {
            if ((project.mutedTracks & (1u << c.track)) != 0) continue;
            if (c.audio == nullptr || to <= c.start || from >= c.start + c.len) continue;
            const auto& src = c.audio->buf;
            const int first = offset + (int) (juce::jmax (0.0, c.start - from) / tps);
            const int last = juce::jmin (n, offset + (int) std::ceil ((juce::jmin (to, (double) c.start + c.len) - from) / tps));
            for (int i = first; i < last; ++i)
            {
                const double ticks = from + (i - offset) * tps - c.start;
                const juce::int64 s = (juce::int64) (juce::jmax (0.0, ticks) / tps * c.audio->rate / rate);
                if (s >= src.getNumSamples()) break;
                for (int ch = 0; ch < 2; ++ch)
                    bus[0].addSample (ch, i, src.getSample (juce::jmin (ch, src.getNumChannels() - 1), (int) s) * 0.8f);
            }
        }
    }
};
