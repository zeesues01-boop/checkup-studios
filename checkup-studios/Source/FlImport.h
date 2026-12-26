// Reader for FL Studio .flp projects and .fst presets (community-documented format).
#pragma once
#include "Engine.h"

namespace fl
{
struct FlPlugin
{
    juce::String internal, name, vendor, vstName;
    juce::String display() const { return vstName.isNotEmpty() ? vstName : internal.isNotEmpty() && internal != "Fruity Wrapper" ? internal : name; }
};
struct Event { int id; juce::uint32 value; const juce::uint8* data; size_t size; };

inline juce::uint32 le (const juce::uint8* d, size_t n)
{
    juce::uint32 v = 0;
    for (size_t i = 0; i < n && i < 4; ++i) v |= (juce::uint32) d[i] << (8 * i);
    return v;
}

inline bool readEvents (const juce::MemoryBlock& m, std::vector<Event>& out, int& ppq)
{
    const auto* d = (const juce::uint8*) m.getData();
    const size_t n = m.getSize();
    if (n < 22 || std::memcmp (d, "FLhd", 4) != 0 || le (d + 4, 4) != 6 || std::memcmp (d + 14, "FLdt", 4) != 0) return false;
    ppq = (int) le (d + 12, 2);
    if (ppq <= 0) return false;
    size_t p = 22;
    while (p < n)
    {
        Event e { d[p++], 0, nullptr, 0 };
        if (e.id < 192) e.size = e.id < 64 ? 1 : e.id < 128 ? 2 : 4;
        else
        {
            int shift = 0; juce::uint8 b = 0;
            do { if (p >= n || shift > 28) return false; b = d[p++]; e.size |= (size_t) (b & 127) << shift; shift += 7; } while (b & 128);
        }
        if (e.size > n - p) return false;
        e.data = d + p;
        if (e.id < 192) e.value = le (e.data, e.size);
        p += e.size;
        out.push_back (e);
    }
    return true;
}

inline juce::String text (const Event& e, bool wide)
{
    juce::String s;
    if (wide)
        for (size_t i = 0; i + 1 < e.size; i += 2)
        {
            juce::juce_wchar c = (juce::juce_wchar) le (e.data + i, 2);
            if (c >= 0xd800 && c < 0xdc00 && i + 3 < e.size) { c = 0x10000 + ((c - 0xd800) << 10) + (le (e.data + i + 2, 2) - 0xdc00); i += 2; }
            if (c == 0) break;
            s += c;
        }
    else
        for (size_t i = 0; i < e.size && e.data[i] != 0; ++i) s += (juce::juce_wchar) e.data[i];
    return s;
}

// The "Fruity Wrapper" data block describes a hosted VST: id (u32), length (u64), bytes.
inline void readWrapper (const Event& e, FlPlugin& p)
{
    if (e.size < 4) return;
    const auto type = le (e.data, 4);
    if (type != 8 && type != 10) return;
    size_t at = 4;
    while (at + 12 <= e.size)
    {
        const auto id = le (e.data + at, 4);
        const juce::uint64 len = le (e.data + at + 4, 4) | ((juce::uint64) le (e.data + at + 8, 4) << 32);
        at += 12;
        if (len > e.size - at) break;
        const auto str = juce::String::fromUTF8 ((const char*) e.data + at, (int) len);
        if (id == 54) p.vstName = str;
        if (id == 56) p.vendor = str;
        at += (size_t) len;
    }
}

// Closest built-in stand-in for an FL Studio plugin, or empty.
inline juce::String equivalent (const juce::String& n, bool instrument)
{
    static const char* table[][2] = {
        { "parametric eq", "cuEQ" }, { "fruity 7 band", "cuEQ" }, { "reeverb", "cuReverb" }, { "reverb", "cuReverb" }, { "convolver", "cuReverb" },
        { "delay", "cuDelay" }, { "multiband compressor", "cuCompressor" }, { "compressor", "cuCompressor" }, { "limiter", "cuLimiter" },
        { "maximus", "cuLimiter" }, { "soundgoodizer", "cuLimiter" }, { "soft clipper", "cuDistortion" }, { "dist", "cuDistortion" },
        { "overdrive", "cuDistortion" }, { "waveshaper", "cuDistortion" }, { "chorus", "cuChorus" }, { "flanger", "cuFlanger" },
        { "phaser", "cuPhaser" }, { "filter", "cuFilter" }, { "love philter", "cuFilter" }, { "stereo", "cuStereo" },
        { "balance", "cuGain" }, { "squeeze", "cuBitcrusher" }, { "gate", "cuGate" }, { "tremolo", "cuTremolo" } };
    const auto l = n.toLowerCase();
    if (instrument)
    {
        if (l.contains ("boobass") || l.contains ("transistor")) return "cuBass";
        if (l.contains ("sytrus") || l.contains ("toxic") || l.contains ("fm")) return "cuFM";
        if (l.contains ("organ")) return "cuOrgan";
        return "cuSynth";
    }
    for (auto& t : table) if (l.contains (t[0])) return t[1];
    return {};
}

// Turns an FL plugin reference into a Plug, noting anything that was substituted.
inline Plug resolve (Engine& eng, const FlPlugin& fp, bool instrument, juce::StringArray& report)
{
    const auto shown = fp.display();
    if (fp.vstName.isNotEmpty())
    {
        juce::PluginDescription d;
        if (eng.host.findByName (fp.vstName, d))
        {
            report.addIfNotAlreadyThere (fp.vstName + ": loaded your VST3 with default settings (FL knob settings are not converted)");
            return eng.createPlug ("vst3:" + d.createIdentifierString(), d.name);
        }
        report.addIfNotAlreadyThere (fp.vstName + ": no matching VST3 found" + juce::String (instrument ? ", using cuSynth" : ", slot left empty"));
        return instrument ? eng.createPlug ("cu:cuSynth") : Plug();
    }
    const auto cu = equivalent (shown, instrument);
    if (cu.isEmpty())
    {
        report.addIfNotAlreadyThere (shown + ": no equivalent, skipped");
        return {};
    }
    report.addIfNotAlreadyThere (shown + " -> " + cu + " (default settings)");
    return eng.createPlug ("cu:" + cu);
}

inline int guessDrum (const juce::String& n)
{
    const auto l = n.toLowerCase();
    return l.contains ("kick") ? 1 : l.contains ("snare") ? 2 : l.contains ("hat") ? 3 : l.contains ("clap") ? 4 : 1;
}

// Looks for a referenced sample next to the project, since FL paths are often machine specific.
inline juce::File findSample (const juce::String& ref, const juce::File& projectDir)
{
    if (ref.isEmpty()) return {};
    const auto unix_ = ref.replaceCharacter ('\\', '/');
    if (juce::File::isAbsolutePath (ref) && juce::File (ref).existsAsFile()) return juce::File (ref);
    const auto name = unix_.fromLastOccurrenceOf ("/", false, false);
    if (name.isEmpty() || name == ".." || name == ".") return {};
    if (projectDir.getChildFile (name).existsAsFile()) return projectDir.getChildFile (name);
    for (auto& f : projectDir.findChildFiles (juce::File::findDirectories, false))
        if (f.getChildFile (name).existsAsFile()) return f.getChildFile (name);
    return {};
}

inline bool importProject (Engine& eng, const juce::File& file, juce::StringArray& report)
{
    juce::MemoryBlock m;
    std::vector<Event> ev;
    int ppq = 96;
    if (file.getSize() > 64 * 1024 * 1024 || ! file.loadFileAsData (m) || ! readEvents (m, ev, ppq)) return false;

    struct Ch { int type = 0; bool enabled = true; juce::String name, sample; FlPlugin plug; float vol = 10000, pan = 6400; int insert = 0; };
    struct Item { int pos, len, index, base, track; };
    struct Ins { juce::String name; std::map<int, FlPlugin> slots; };
    std::map<int, Ch> channels;
    std::map<int, juce::String> patternNames;
    std::map<int, std::vector<std::pair<int, Note>>> patternNotes;
    std::vector<Item> items;
    std::vector<Ins> inserts;
    FlPlugin slot;
    double bpm = 130;
    bool wide = true, mixer = false;
    int ch = -1, pat = 0, maxTrack = 499;
    auto tick = [ppq] (juce::uint32 t) { return (int) juce::jmin<juce::int64> ((juce::int64) t * kPPQ / ppq, 10000000); };

    for (auto& e : ev)
    {
        switch (e.id)
        {
            case 199:
            {
                const auto v = juce::StringArray::fromTokens (text (e, false), ".", "");
                const int major = v[0].getIntValue(), minor = v[1].getIntValue(), patch = v[2].getIntValue();
                wide = major > 11 || (major == 11 && minor >= 5);
                if (major < 12 || (major == 12 && (minor < 9 || (minor == 9 && patch < 1)))) maxTrack = 198;
                break;
            }
            case 66:  bpm = e.value; break;
            case 156: bpm = e.value / 1000.0; break;
            case 64:  ch = (int) e.value; channels[ch]; break;
            case 21:  if (ch >= 0 && ! mixer) channels[ch].type = (int) e.value; break;
            case 0:   if (ch >= 0 && ! mixer) channels[ch].enabled = e.value != 0; break;
            case 22:  if (ch >= 0 && ! mixer) channels[ch].insert = juce::jlimit (0, 125, (int) (juce::int8) e.value); break;
            case 196: if (ch >= 0 && ! mixer) channels[ch].sample = text (e, wide); break;
            case 192: if (ch >= 0 && ! mixer && channels[ch].name.isEmpty()) channels[ch].name = text (e, wide); break;
            case 219:
                if (ch >= 0 && ! mixer && e.size >= 8)
                {
                    channels[ch].pan = (float) (juce::int32) le (e.data, 4);
                    channels[ch].vol = (float) le (e.data + 4, 4);
                }
                break;
            case 201: if (mixer) slot.internal = text (e, wide); else if (ch >= 0) channels[ch].plug.internal = text (e, wide); break;
            case 203: if (mixer) slot.name = text (e, wide); else if (ch >= 0) channels[ch].plug.name = channels[ch].name = text (e, wide); break;
            case 213: readWrapper (e, mixer ? slot : ch >= 0 ? channels[ch].plug : slot); break;
            case 65:  pat = (int) e.value; patternNames[pat]; break;
            case 193: patternNames[pat] = text (e, wide); break;
            case 224:
                for (size_t i = 0; i + 24 <= e.size; i += 24)
                {
                    const auto* d = e.data + i;
                    Note nt;
                    nt.start = tick (le (d, 4));
                    nt.len = juce::jmax (1, tick (le (d + 8, 4)));
                    nt.key = juce::jlimit (0, 127, (int) le (d + 12, 2));
                    nt.vel = juce::jlimit (0.05f, 1.0f, d[21] / 128.0f);
                    if (le (d + 8, 4) == 0) nt.len = kStep;
                    patternNotes[pat].push_back ({ (int) le (d + 6, 2), nt });
                }
                break;
            case 233:
            {
                const size_t step = (e.size % 60 == 0) ? 60 : 32;
                if (e.size % step != 0) { report.add ("Playlist uses an unknown layout and was skipped"); break; }
                if (! items.empty()) break;          // first arrangement only
                for (size_t i = 0; i + step <= e.size; i += step)
                {
                    const auto* d = e.data + i;
                    items.push_back ({ tick (le (d, 4)), tick (le (d + 8, 4)), (int) le (d + 6, 2), (int) le (d + 4, 2), juce::jlimit (0, 499, maxTrack - (int) le (d + 12, 2)) });
                }
                break;
            }
            case 236: mixer = true; inserts.push_back ({}); slot = {}; break;
            case 204: if (! inserts.empty()) inserts.back().name = text (e, wide); break;
            case 98:
                if (! inserts.empty() && slot.display().isNotEmpty() && e.value < (juce::uint32) kSlots) inserts.back().slots[(int) e.value] = slot;
                slot = {};
                break;
            default: break;
        }
    }

    if (channels.empty() && patternNames.empty()) return false;

    eng.stop();
    Project p;
    p.patterns.clear();
    p.bpm = juce::jlimit (20.0, 400.0, bpm);
    { const juce::ScopedLock sl (eng.lock); eng.project = std::move (p); eng.currentPattern = 0; }

    std::map<int, int> channelMap, patternMap;
    for (auto& [iid, c] : channels)
    {
        if (c.type == 5 || c.type == 3) { report.addIfNotAlreadyThere (c.type == 5 ? "Automation clips are not converted" : "Layer channels are not converted"); continue; }
        const auto name = c.name.isNotEmpty() ? c.name : c.plug.display().isNotEmpty() ? c.plug.display() : "Channel " + juce::String (iid + 1);
        if (c.plug.internal == "MIDI Out") { report.addIfNotAlreadyThere ("MIDI Out channels are not converted"); continue; }
        // audio-clip and sampler channels have no internal plugin name; drum synths become sampler drums
        const bool isPlugin = (c.type == 2 || c.type == 4) && c.sample.isEmpty()
                              && (c.plug.vstName.isNotEmpty() || (c.plug.internal.isNotEmpty() && ! c.plug.internal.containsIgnoreCase ("kick")));
        Plug plug;
        if (isPlugin) plug = resolve (eng, c.plug, true, report);
        if (plug.id.isEmpty())
        {
            plug = eng.createPlug ("cu:cuSampler");
            auto* s = static_cast<CuSampler*> (plug.proc.get());
            const auto f = findSample (c.sample, file.getParentDirectory());
            if (f == juce::File() || ! s->loadFile (f))
            {
                *s->params[0] = (float) guessDrum (name + c.sample);
                if (c.sample.isNotEmpty()) report.addIfNotAlreadyThere ("Sample not found, using a built-in drum: " + c.sample.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false));
            }
        }
        auto* made = eng.addChannel (name, std::move (plug));
        made->vol = juce::jlimit (0.0f, 1.0f, c.vol / 12800.0f);
        made->pan = juce::jlimit (-1.0f, 1.0f, (c.pan - 6400.0f) / 6400.0f);
        made->mute = ! c.enabled;
        made->insert = c.insert;
        channelMap[iid] = made->id;
    }

    const juce::ScopedLock sl (eng.lock);
    auto& pr = eng.project;
    for (auto& [num, name] : patternNames)
    {
        Pattern pt; pt.name = name.isNotEmpty() ? name : "Pattern " + juce::String (num);
        int end = 0;
        for (auto& [rack, nt] : patternNotes[num])
            if (channelMap.count (rack)) { pt.notes[channelMap[rack]].push_back (nt); end = juce::jmax (end, nt.start + nt.len); }
        pt.bars = juce::jlimit (1, 999, (end + kBar - 1) / kBar);
        patternMap[num] = (int) pr.patterns.size();
        pr.patterns.push_back (std::move (pt));
    }
    if (pr.patterns.empty()) pr.patterns.push_back ({ "Pattern 1", 1, {} });

    for (auto& it : items)
    {
        if (it.index > it.base)
        {
            if (patternMap.count (it.index - it.base)) pr.clips.push_back ({ it.track, it.pos, juce::jmax (1, it.len), patternMap[it.index - it.base], {}, {} });
        }
        else if (channels.count (it.index))
        {
            const auto f = findSample (channels[it.index].sample, file.getParentDirectory());
            if (auto a = f != juce::File() ? loadAudio (f) : nullptr) pr.clips.push_back ({ it.track, it.pos, juce::jmax (1, it.len), 0, f.getFullPathName(), a });
            else if (channels[it.index].type != 5) report.addIfNotAlreadyThere ("An audio clip was skipped because its file was not found");
        }
    }

    int used = kInserts + 1;
    for (int i = 0; i < (int) inserts.size() && i <= 125; ++i)
        if (! inserts[(size_t) i].slots.empty() || inserts[(size_t) i].name.isNotEmpty()) used = juce::jmax (used, i + 1);
    for (auto& c : pr.channels) used = juce::jmax (used, c->insert + 1);
    pr.ensureInserts (used);
    for (int i = 0; i < juce::jmin (used, (int) inserts.size()); ++i)
    {
        auto& in = *pr.inserts[(size_t) i];
        if (inserts[(size_t) i].name.isNotEmpty()) in.name = inserts[(size_t) i].name;
        for (auto& [s, fp] : inserts[(size_t) i].slots) in.slots[s] = resolve (eng, fp, false, report);
    }
    return true;
}

inline bool readPreset (const juce::File& file, FlPlugin& out)
{
    juce::MemoryBlock m;
    std::vector<Event> ev;
    int ppq = 96;
    if (file.getSize() > 16 * 1024 * 1024 || ! file.loadFileAsData (m) || ! readEvents (m, ev, ppq)) return false;
    for (auto& e : ev)
    {
        const bool wide = e.size >= 2 && e.data[1] == 0;     // old and new presets differ in text encoding
        if (e.id == 201) out.internal = text (e, wide);
        if (e.id == 203) out.name = text (e, wide);
        if (e.id == 213) readWrapper (e, out);
    }
    if (out.display().isEmpty()) out.name = file.getFileNameWithoutExtension();
    return true;
}
} // namespace fl
