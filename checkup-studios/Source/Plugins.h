// Built-in "cu" instruments and effects.
#pragma once
#include <JuceHeader.h>
#include <complex>

constexpr float kPi = juce::MathConstants<float>::pi;

class CuPlugin : public juce::AudioProcessor
{
public:
    CuPlugin (const juce::String& n, bool isSynth)
        : AudioProcessor (isSynth ? BusesProperties().withOutput ("Out", juce::AudioChannelSet::stereo())
                                  : BusesProperties().withInput ("In", juce::AudioChannelSet::stereo())
                                                     .withOutput ("Out", juce::AudioChannelSet::stereo())),
          name (n), synth (isSynth) {}

    const juce::String getName() const override            { return name; }
    bool acceptsMidi() const override                      { return synth; }
    bool producesMidi() const override                     { return false; }
    double getTailLengthSeconds() const override           { return 2.0; }
    int getNumPrograms() override                          { return 1; }
    int getCurrentProgram() override                       { return 0; }
    void setCurrentProgram (int) override                  {}
    const juce::String getProgramName (int) override       { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    bool hasEditor() const override                        { return false; } // the app draws cu editors
    juce::AudioProcessorEditor* createEditor() override    { return nullptr; }
    void releaseResources() override                       {}
    void prepareToPlay (double rate, int) override         { sr = rate; reset(); }

    void getStateInformation (juce::MemoryBlock& d) override
    {
        juce::XmlElement x ("cu");
        for (auto* p : params) x.setAttribute (p->paramID, (double) p->get());
        saveExtra (x);
        copyXmlToBinary (x, d);
    }
    void setStateInformation (const void* d, int n) override
    {
        if (auto x = getXmlFromBinary (d, n))
        {
            for (auto* p : params)
                if (x->hasAttribute (p->paramID)) *p = (float) x->getDoubleAttribute (p->paramID);
            loadExtra (*x);
        }
    }
    virtual bool isIdle() const { return false; }   // true when an instrument has nothing left to play
    virtual void saveExtra (juce::XmlElement&) {}
    virtual void loadExtra (const juce::XmlElement&) {}

    std::vector<juce::AudioParameterFloat*> params;
    juce::StringArray choices;   // names for the first parameter when it is a selector

    void add (const juce::String& id, float lo, float hi, float def, float mid = 0.0f)
    {
        juce::NormalisableRange<float> r (lo, hi);
        if (mid > lo && mid < hi) r.setSkewForCentre (mid);
        auto* p = new juce::AudioParameterFloat (juce::ParameterID (id, 1), id, r, def);
        addParameter (p);
        params.push_back (p);
    }
    float v (int i) const { return params[(size_t) i]->get(); }

protected:
    double sr = 44100.0;
    juce::String name;
    bool synth;
};

//============================================================================== effects
struct CuEQ : CuPlugin
{
    CuEQ() : CuPlugin ("cuEQ", false)
    {
        add ("Low Freq", 30, 500, 120, 120);      add ("Low dB", -18, 18, 0);
        add ("Mid1 Freq", 100, 4000, 500, 600);   add ("Mid1 dB", -18, 18, 0);
        add ("Mid2 Freq", 500, 10000, 2500, 2500);add ("Mid2 dB", -18, 18, 0);
        add ("High Freq", 2000, 18000, 8000, 7000); add ("High dB", -18, 18, 0);
    }
    juce::IIRCoefficients band (int b, double rate) const
    {
        const double f = juce::jmin ((double) v (b * 2), rate * 0.45);
        const float g = juce::Decibels::decibelsToGain (v (b * 2 + 1));
        if (b == 0) return juce::IIRCoefficients::makeLowShelf (rate, f, 0.707, g);
        if (b == 3) return juce::IIRCoefficients::makeHighShelf (rate, f, 0.707, g);
        return juce::IIRCoefficients::makePeakFilter (rate, f, 1.0, g);
    }
    float responseDb (double freq) const
    {
        double mag = 1.0;
        const auto z = std::polar (1.0, -juce::MathConstants<double>::twoPi * freq / sr);
        for (int b = 0; b < 4; ++b)
        {
            const auto c = band (b, sr);
            const auto* k = c.coefficients;
            mag *= std::abs (((double) k[0] + (double) k[1] * z + (double) k[2] * z * z)
                             / (1.0 + (double) k[3] * z + (double) k[4] * z * z));
        }
        return (float) juce::Decibels::gainToDecibels (mag);
    }
    void reset() override { for (auto& b : f) for (auto& c : b) c.reset(); }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        for (int b = 0; b < 4; ++b)
        {
            const auto c = band (b, sr);
            for (int ch = 0; ch < 2; ++ch)
            {
                f[b][ch].setCoefficients (c);
                f[b][ch].processSamples (buf.getWritePointer (ch), buf.getNumSamples());
            }
        }
    }
    juce::IIRFilter f[4][2];
};

struct CuDelay : CuPlugin
{
    CuDelay() : CuPlugin ("cuDelay", false)
    { add ("Time ms", 10, 1500, 375, 300); add ("Feedback", 0, 0.95f, 0.4f); add ("PingPong", 0, 1, 1);
      add ("Tone", 0.05f, 1, 0.6f); add ("Mix", 0, 1, 0.3f); }
    void reset() override { line.setSize (2, (int) (sr * 1.6) + 8); line.clear(); w = 0; lp[0] = lp[1] = 0; }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        const int len = line.getNumSamples();
        const int d = juce::jlimit (1, len - 1, (int) (v (0) * 0.001 * sr));
        const bool ping = v (2) >= 0.5f;
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            float out[2];
            for (int ch = 0; ch < 2; ++ch)
            {
                out[ch] = line.getSample (ch, (w - d + len) % len);
                lp[ch] += v (3) * (out[ch] - lp[ch]);
            }
            for (int ch = 0; ch < 2; ++ch)
            {
                const float in = ping ? (ch == 0 ? 0.5f * (buf.getSample (0, i) + buf.getSample (1, i)) : 0.0f)
                                      : buf.getSample (ch, i);
                line.setSample (ch, w, in + lp[ping ? 1 - ch : ch] * v (1));
                buf.addSample (ch, i, out[ch] * v (4));
            }
            w = (w + 1) % len;
        }
    }
    juce::AudioBuffer<float> line; int w = 0; float lp[2] = {};
};

struct CuReverb : CuPlugin
{
    CuReverb() : CuPlugin ("cuReverb", false)
    { add ("Size", 0, 1, 0.6f); add ("Damping", 0, 1, 0.5f); add ("Width", 0, 1, 1); add ("Wet", 0, 1, 0.3f); add ("Dry", 0, 1, 0.8f); }
    void reset() override { r.setSampleRate (sr); r.reset(); }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        juce::Reverb::Parameters p;
        p.roomSize = v (0); p.damping = v (1); p.width = v (2); p.wetLevel = v (3); p.dryLevel = v (4) * 0.5f;
        r.setParameters (p);
        r.processStereo (buf.getWritePointer (0), buf.getWritePointer (1), buf.getNumSamples());
    }
    juce::Reverb r;
};

// cuCompressor, cuLimiter and cuGate share one envelope follower.
struct CuDynamics : CuPlugin
{
    enum Kind { comp, limit, gate };
    CuDynamics (Kind k) : CuPlugin (k == comp ? "cuCompressor" : k == limit ? "cuLimiter" : "cuGate", false), kind (k)
    {
        if (k == comp)  { add ("Threshold dB", -60, 0, -18); add ("Ratio", 1, 20, 4, 4); add ("Attack ms", 0.1f, 100, 10, 10); add ("Release ms", 10, 1000, 120, 150); add ("Makeup dB", 0, 24, 3); }
        if (k == limit) { add ("Drive dB", 0, 24, 0); add ("Ceiling dB", -24, 0, -0.3f); add ("Release ms", 1, 500, 60, 60); }
        if (k == gate)  { add ("Threshold dB", -80, 0, -40); add ("Attack ms", 0.1f, 50, 1, 5); add ("Release ms", 10, 1000, 100, 150); }
    }
    void reset() override { env = 0; gain = 1; }
    float coeff (float ms) const { return std::exp (-1.0f / (float) (ms * 0.001 * sr)); }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            float l = buf.getSample (0, i), r = buf.getSample (1, i);
            if (kind == limit) { const float d = juce::Decibels::decibelsToGain (v (0)); l *= d; r *= d; }
            const float peak = juce::jmax (std::abs (l), std::abs (r));
            float g = 1;
            if (kind == comp)
            {
                env = peak + coeff (peak > env ? v (2) : v (3)) * (env - peak);
                const float over = juce::Decibels::gainToDecibels (env) - v (0);
                g = juce::Decibels::decibelsToGain ((over > 0 ? over * (1.0f / v (1) - 1.0f) : 0.0f) + v (4));
            }
            else if (kind == limit)
            {
                const float ceil = juce::Decibels::decibelsToGain (v (1));
                const float want = peak > ceil ? ceil / peak : 1.0f;
                gain = want < gain ? want : want + coeff (v (2)) * (gain - want);
                g = gain;
            }
            else
            {
                env = juce::jmax (peak, env * coeff (20));
                const float want = juce::Decibels::gainToDecibels (env) > v (0) ? 1.0f : 0.0f;
                gain = want + coeff (want > gain ? v (1) : v (2)) * (gain - want);
                g = gain;
            }
            buf.setSample (0, i, l * g);
            buf.setSample (1, i, r * g);
        }
    }
    Kind kind; float env = 0, gain = 1;
};

struct CuFilter : CuPlugin
{
    CuFilter() : CuPlugin ("cuFilter", false)
    { choices = { "Low pass", "High pass", "Band pass" }; add ("Mode", 0, 2, 0); add ("Cutoff", 30, 18000, 2000, 1000); add ("Resonance", 0.5f, 10, 0.8f, 2); }
    void reset() override { for (auto& x : f) x.reset(); }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        const int m = juce::roundToInt (v (0));
        const double hz = juce::jmin ((double) v (1), sr * 0.45), q = v (2);
        const auto c = m == 0 ? juce::IIRCoefficients::makeLowPass (sr, hz, q)
                     : m == 1 ? juce::IIRCoefficients::makeHighPass (sr, hz, q)
                              : juce::IIRCoefficients::makeBandPass (sr, hz, q);
        for (int ch = 0; ch < 2; ++ch) { f[ch].setCoefficients (c); f[ch].processSamples (buf.getWritePointer (ch), buf.getNumSamples()); }
    }
    juce::IIRFilter f[2];
};

// cuChorus and cuFlanger: modulated delay line.
struct CuModDelay : CuPlugin
{
    CuModDelay (bool fl) : CuPlugin (fl ? "cuFlanger" : "cuChorus", false), flanger (fl)
    { add ("Rate Hz", 0.05f, 8, fl ? 0.25f : 0.9f, 1); add ("Depth", 0, 1, 0.6f); add ("Feedback", 0, 0.9f, fl ? 0.6f : 0.0f); add ("Mix", 0, 1, 0.5f); }
    void reset() override { line.setSize (2, (int) (sr * 0.06) + 8); line.clear(); w = 0; ph = 0; }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        const int len = line.getNumSamples();
        const float base = flanger ? 0.001f : 0.012f, range = flanger ? 0.004f : 0.008f;
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                const float lfo = 0.5f + 0.5f * std::sin (2 * kPi * (ph + ch * 0.25f));
                float rd = (float) w - (float) ((base + range * v (1) * lfo) * sr);
                while (rd < 0) rd += (float) len;
                const int a = (int) rd % len; const float fr = rd - std::floor (rd);
                const float d = line.getSample (ch, a) * (1 - fr) + line.getSample (ch, (a + 1) % len) * fr;
                const float in = buf.getSample (ch, i);
                line.setSample (ch, w, in + d * v (2));
                buf.setSample (ch, i, in * (1 - v (3) * 0.5f) + d * v (3));
            }
            w = (w + 1) % len;
            ph += v (0) / (float) sr; if (ph >= 1) ph -= 1;
        }
    }
    bool flanger; juce::AudioBuffer<float> line; int w = 0; float ph = 0;
};

struct CuPhaser : CuPlugin
{
    CuPhaser() : CuPlugin ("cuPhaser", false)
    { add ("Rate Hz", 0.05f, 8, 0.4f, 1); add ("Depth", 0, 1, 0.8f); add ("Feedback", 0, 0.9f, 0.4f); add ("Mix", 0, 1, 0.5f); }
    void reset() override { juce::zeromem (z, sizeof (z)); fb[0] = fb[1] = 0; ph = 0; }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const float lfo = 0.5f + 0.5f * std::sin (2 * kPi * ph);
            const float hz = 200.0f * std::pow (20.0f, lfo * v (1));
            const float t = std::tan (kPi * hz / (float) sr), a = (t - 1) / (t + 1);
            for (int ch = 0; ch < 2; ++ch)
            {
                const float in = buf.getSample (ch, i);
                float x = in + fb[ch] * v (2);
                for (int s = 0; s < 6; ++s) { const float y = a * x + z[ch][s]; z[ch][s] = x - a * y; x = y; }
                fb[ch] = x;
                buf.setSample (ch, i, in * (1 - v (3) * 0.5f) + x * v (3) * 0.5f);
            }
            ph += v (0) / (float) sr; if (ph >= 1) ph -= 1;
        }
    }
    float z[2][6] = {}, fb[2] = {}, ph = 0;
};

struct CuTremolo : CuPlugin
{
    CuTremolo() : CuPlugin ("cuTremolo", false) { add ("Rate Hz", 0.1f, 20, 5, 4); add ("Depth", 0, 1, 0.7f); add ("Autopan", 0, 1, 0); }
    void reset() override { ph = 0; }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            for (int ch = 0; ch < 2; ++ch)
            {
                const float off = v (2) >= 0.5f ? ch * 0.5f : 0.0f;
                buf.setSample (ch, i, buf.getSample (ch, i) * (1 - v (1) * (0.5f + 0.5f * std::sin (2 * kPi * (ph + off)))));
            }
            ph += v (0) / (float) sr; if (ph >= 1) ph -= 1;
        }
    }
    float ph = 0;
};

struct CuDistortion : CuPlugin
{
    CuDistortion() : CuPlugin ("cuDistortion", false)
    { choices = { "Soft", "Hard", "Fold" }; add ("Type", 0, 2, 0); add ("Drive dB", 0, 40, 12); add ("Output dB", -24, 6, -6); add ("Mix", 0, 1, 1); }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        const int t = juce::roundToInt (v (0));
        const float d = juce::Decibels::decibelsToGain (v (1)), o = juce::Decibels::decibelsToGain (v (2)), m = v (3);
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* p = buf.getWritePointer (ch);
            for (int i = 0; i < buf.getNumSamples(); ++i)
            {
                const float x = p[i] * d;
                const float y = t == 0 ? std::tanh (x) : t == 1 ? juce::jlimit (-1.0f, 1.0f, x) : std::sin (x);
                p[i] = p[i] * (1 - m) + y * o * m;
            }
        }
    }
};

struct CuBitcrusher : CuPlugin
{
    CuBitcrusher() : CuPlugin ("cuBitcrusher", false) { add ("Bits", 2, 16, 8); add ("Downsample", 1, 40, 4, 8); add ("Mix", 0, 1, 1); }
    void reset() override { hold[0] = hold[1] = 0; count = 0; }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        const float steps = std::pow (2.0f, v (0) - 1);
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const bool take = count <= 0;
            if (take) count += v (1);
            count -= 1;
            for (int ch = 0; ch < 2; ++ch)
            {
                const float in = buf.getSample (ch, i);
                if (take) hold[ch] = std::round (in * steps) / steps;
                buf.setSample (ch, i, in * (1 - v (2)) + hold[ch] * v (2));
            }
        }
    }
    float hold[2] = {}, count = 0;
};

struct CuStereo : CuPlugin
{
    CuStereo() : CuPlugin ("cuStereo", false) { add ("Width", 0, 2, 1.3f); }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        for (int i = 0; i < buf.getNumSamples(); ++i)
        {
            const float l = buf.getSample (0, i), r = buf.getSample (1, i);
            const float m = 0.5f * (l + r), s = 0.5f * (l - r) * v (0);
            buf.setSample (0, i, m + s);
            buf.setSample (1, i, m - s);
        }
    }
};

struct CuGain : CuPlugin
{
    CuGain() : CuPlugin ("cuGain", false) { add ("Gain dB", -48, 24, 0); add ("Pan", -1, 1, 0); }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override
    {
        const float g = juce::Decibels::decibelsToGain (v (0), -47.9f);
        buf.applyGain (0, 0, buf.getNumSamples(), g * juce::jmin (1.0f, 1 - v (1)));
        buf.applyGain (1, 0, buf.getNumSamples(), g * juce::jmin (1.0f, 1 + v (1)));
    }
};

//============================================================================== instruments
struct CuSynth : CuPlugin
{
    enum Kind { poly, bass, fm, organ };
    struct Voice { int key = -1; bool held = false; float vel = 0, env = 0, fenv = 1, p1 = 0, p2 = 0, low = 0, bp = 0; int stage = 0; juce::uint32 age = 0; };

    CuSynth (Kind k) : CuPlugin (k == poly ? "cuSynth" : k == bass ? "cuBass" : k == fm ? "cuFM" : "cuOrgan", true), kind (k)
    {
        add ("Attack", 0.001f, 2, k == poly ? 0.01f : 0.003f, 0.2f);
        add ("Decay", 0.01f, 3, 0.3f, 0.4f);
        add ("Sustain", 0, 1, k == fm ? 0.3f : 0.7f);
        add ("Release", 0.005f, 3, k == organ ? 0.03f : 0.2f, 0.3f);
        add (k == fm ? "Ratio" : k == organ ? "Drawbars" : "Detune", 0, k == fm ? 12.0f : 1.0f, k == fm ? 2.0f : 0.3f);
        add (k == fm ? "Index" : "Cutoff", k == fm ? 0.0f : 60.0f, k == fm ? 12.0f : 16000.0f, k == fm ? 3.0f : k == bass ? 500.0f : k == organ ? 9000.0f : 4000.0f, k == fm ? 3.0f : 1200.0f);
        add ("Env Amount", 0, 1, k == bass ? 0.6f : 0.2f);
        add ("Gain", 0, 1, 0.5f);
    }
    void reset() override { for (auto& x : voices) x = {}; }
    bool isIdle() const override { for (auto& x : voices) if (x.key >= 0) return false; return true; }

    void noteOn (int key, float vel)
    {
        Voice* best = &voices[0];
        for (auto& x : voices)
        {
            if (x.key < 0) { best = &x; break; }
            if (x.age < best->age) best = &x;
        }
        *best = {};
        best->key = key; best->vel = vel; best->held = true; best->age = ++clock;
    }
    void render (juce::AudioBuffer<float>& buf, int from, int to)
    {
        const float aInc = 1.0f / (float) (v (0) * sr), dec = std::exp (-4.0f / (float) (v (1) * sr)),
                    rel = std::exp (-5.0f / (float) (v (3) * sr)), sus = v (2);
        for (auto& x : voices)
        {
            if (x.key < 0) continue;
            const float inc = (float) (juce::MidiMessage::getMidiNoteInHertz (x.key) / sr);
            for (int i = from; i < to; ++i)
            {
                if (! x.held)          x.env *= rel;
                else if (x.stage == 0) { x.env += aInc; if (x.env >= 1) { x.env = 1; x.stage = 1; } }
                else                   x.env = sus + (x.env - sus) * dec;
                x.fenv *= dec;
                if (! x.held && x.env < 0.0005f) { x.key = -1; break; }

                float s = 0;
                if (kind == poly)      s = 0.5f * ((2 * x.p1 - 1) + (2 * x.p2 - 1));
                else if (kind == bass) s = 0.5f * (x.p1 < 0.5f ? 1.0f : -1.0f) + 0.6f * std::sin (2 * kPi * x.p2);
                else if (kind == fm)   s = std::sin (2 * kPi * x.p1 + v (5) * (0.3f + x.fenv * v (6)) * std::sin (2 * kPi * x.p2));
                else
                {
                    const float w = 2 * kPi * x.p1;
                    s = 0.55f * std::sin (w) + 0.3f * std::sin (2 * w) + v (4) * (0.3f * std::sin (3 * w) + 0.2f * std::sin (4 * w) + 0.15f * std::sin (8 * w));
                }
                x.p1 += inc;
                x.p2 += kind == poly ? inc * (1.0f + v (4) * 0.02f) : kind == bass ? inc * 0.5f : kind == fm ? inc * v (4) : 0.0f;
                x.p1 -= std::floor (x.p1); x.p2 -= std::floor (x.p2);

                if (kind != fm)
                {
                    const float hz = juce::jmin (v (5) * (1 + 6 * v (6) * x.fenv), (float) sr * 0.18f);
                    const float f = 2 * std::sin (kPi * hz / (float) sr);
                    x.low += f * x.bp;
                    const float high = s - x.low - 1.2f * x.bp;
                    x.bp += f * high;
                    s = x.low;
                }
                s *= x.env * x.vel * v (7) * 0.6f;
                buf.addSample (0, i, s);
                buf.addSample (1, i, s);
            }
        }
    }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override
    {
        buf.clear();
        int pos = 0;
        for (const auto m : midi)
        {
            render (buf, pos, m.samplePosition); pos = m.samplePosition;
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) noteOn (msg.getNoteNumber(), msg.getFloatVelocity());
            else if (msg.isNoteOff()) { for (auto& x : voices) if (x.key == msg.getNoteNumber()) x.held = false; }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) reset();
        }
        render (buf, pos, buf.getNumSamples());
    }
    Kind kind; Voice voices[16]; juce::uint32 clock = 0;
};

struct CuSampler : CuPlugin
{
    struct Voice { double pos = -1; double inc = 1; float vel = 0, env = 1; };

    CuSampler (int sound = 1) : CuPlugin ("cuSampler", true)
    {
        choices = { "File", "Kick", "Snare", "Hat", "Clap" };
        add ("Sound", 0, 4, (float) sound); add ("Tune st", -24, 24, 0); add ("Decay", 0.02f, 8, 8, 0.6f); add ("Gain", 0, 1.5f, 0.8f);
        makeDrums();
    }
    void makeDrums()
    {
        juce::Random rnd (1234);
        for (int k = 0; k < 4; ++k)
        {
            const double secs = k == 0 ? 0.5 : k == 1 ? 0.3 : k == 2 ? 0.09 : 0.3;
            auto& b = drum[k];
            b.setSize (1, (int) (44100 * secs));
            double ph = 0; float prev = 0;
            for (int i = 0; i < b.getNumSamples(); ++i)
            {
                const double t = i / 44100.0;
                const float n = rnd.nextFloat() * 2 - 1, hp = n - prev; prev = n;
                double s = 0;
                if (k == 0) { ph += (48 + 130 * std::exp (-t * 30)) / 44100.0; s = std::sin (2 * kPi * ph) * std::exp (-t * 7); }
                if (k == 1) { ph += 190 / 44100.0; s = 0.45 * std::sin (2 * kPi * ph) * std::exp (-t * 22) + 0.55 * n * std::exp (-t * 16); }
                if (k == 2) s = 0.4 * hp * std::exp (-t * 55);
                if (k == 3) s = 0.45 * hp * (t < 0.03 ? std::exp (-std::fmod (t, 0.01) * 300) : std::exp (-(t - 0.03) * 16));
                b.setSample (0, i, (float) s);
            }
        }
    }
    bool loadFile (const juce::File& f)
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
        if (r == nullptr || r->lengthInSamples <= 0) return false;
        const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 120));
        juce::AudioBuffer<float> b ((int) juce::jmin (2u, r->numChannels), n);
        r->read (&b, 0, n, 0, true, true);
        const juce::SpinLock::ScopedLockType l (lock);
        sample = std::move (b); sampleRate = r->sampleRate; path = f.getFullPathName();
        for (auto& x : voices) x.pos = -1;
        *params[0] = 0.0f;
        return true;
    }
    void saveExtra (juce::XmlElement& x) override { x.setAttribute ("file", path); }
    void loadExtra (const juce::XmlElement& x) override
    {
        const auto p = x.getStringAttribute ("file");
        const float sound = v (0);
        if (juce::File::isAbsolutePath (p) && loadFile (juce::File (p))) *params[0] = sound;
        else path = p;
    }
    void reset() override { for (auto& x : voices) x.pos = -1; }
    bool isIdle() const override { for (auto& x : voices) if (x.pos >= 0) return false; return true; }
    void render (juce::AudioBuffer<float>& buf, int from, int to)
    {
        const int snd = juce::roundToInt (v (0));
        const auto& src = snd == 0 ? sample : drum[snd - 1];
        const double rate = snd == 0 ? sampleRate : 44100.0;
        if (src.getNumSamples() < 2) return;
        const float dec = std::exp (-4.0f / (float) (v (2) * sr));
        for (auto& x : voices)
        {
            for (int i = from; i < to && x.pos >= 0; ++i)
            {
                const int a = (int) x.pos;
                if (a >= src.getNumSamples() - 1 || x.env < 0.001f) { x.pos = -1; break; }
                const float fr = (float) (x.pos - a);
                for (int ch = 0; ch < 2; ++ch)
                {
                    const int c = juce::jmin (ch, src.getNumChannels() - 1);
                    buf.addSample (ch, i, (src.getSample (c, a) * (1 - fr) + src.getSample (c, a + 1) * fr) * x.env * x.vel * v (3));
                }
                x.pos += x.inc * rate / sr;
                x.env *= dec;
            }
        }
    }
    void processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) override
    {
        buf.clear();
        const juce::SpinLock::ScopedTryLockType l (lock);
        if (! l.isLocked()) return;
        int pos = 0;
        for (const auto m : midi)
        {
            render (buf, pos, m.samplePosition); pos = m.samplePosition;
            const auto msg = m.getMessage();
            if (msg.isNoteOn())
            {
                auto& x = voices[next++ % 8];
                x = { 0.0, std::pow (2.0, (msg.getNoteNumber() - 60 + v (1)) / 12.0), msg.getFloatVelocity(), 1.0f };
            }
            else if (msg.isAllNotesOff() || msg.isAllSoundOff()) reset();
        }
        render (buf, pos, buf.getNumSamples());
    }
    juce::AudioBuffer<float> drum[4], sample;
    double sampleRate = 44100.0; juce::String path; juce::SpinLock lock;
    Voice voices[8]; juce::uint32 next = 0;
};

//============================================================================== registry
inline juce::StringArray cuInstrumentNames() { return { "cuSampler", "cuSynth", "cuBass", "cuFM", "cuOrgan" }; }
inline juce::StringArray cuEffectNames()
{
    return { "cuEQ", "cuDelay", "cuReverb", "cuCompressor", "cuLimiter", "cuGate", "cuFilter", "cuChorus",
             "cuFlanger", "cuPhaser", "cuTremolo", "cuDistortion", "cuBitcrusher", "cuStereo", "cuGain" };
}
inline std::unique_ptr<juce::AudioProcessor> makeCu (const juce::String& n)
{
    using P = std::unique_ptr<juce::AudioProcessor>;
    if (n == "cuSampler")    return P (new CuSampler());
    if (n == "cuSynth")      return P (new CuSynth (CuSynth::poly));
    if (n == "cuBass")       return P (new CuSynth (CuSynth::bass));
    if (n == "cuFM")         return P (new CuSynth (CuSynth::fm));
    if (n == "cuOrgan")      return P (new CuSynth (CuSynth::organ));
    if (n == "cuEQ")         return P (new CuEQ());
    if (n == "cuDelay")      return P (new CuDelay());
    if (n == "cuReverb")     return P (new CuReverb());
    if (n == "cuCompressor") return P (new CuDynamics (CuDynamics::comp));
    if (n == "cuLimiter")    return P (new CuDynamics (CuDynamics::limit));
    if (n == "cuGate")       return P (new CuDynamics (CuDynamics::gate));
    if (n == "cuFilter")     return P (new CuFilter());
    if (n == "cuChorus")     return P (new CuModDelay (false));
    if (n == "cuFlanger")    return P (new CuModDelay (true));
    if (n == "cuPhaser")     return P (new CuPhaser());
    if (n == "cuTremolo")    return P (new CuTremolo());
    if (n == "cuDistortion") return P (new CuDistortion());
    if (n == "cuBitcrusher") return P (new CuBitcrusher());
    if (n == "cuStereo")     return P (new CuStereo());
    if (n == "cuGain")       return P (new CuGain());
    return {};
}
