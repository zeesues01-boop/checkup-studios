// Checkup Studios interface: toolbar, browser, channel rack, piano roll, playlist, mixer.
#pragma once
#include "FlImport.h"
#include "Scanner.h"
#include <BinaryData.h>

namespace col
{
const juce::Colour bg (0xff01040b), panel (0xff050d1c), raised (0xff0b1a33), dark (0xff02070f), line (0xff15355f), text (0xffd2ecff),
                   dim (0xff6f9ac4), accent (0xff2e8bff), accent2 (0xff55d6ff), green (0xff6dff9c), teal (0xff4fc8ff), plum (0xffb05cff);
inline bool glow = true;    // switched off in low-end mode
inline juce::Colour forIndex (int i) { return juce::Colour::fromHSV (std::fmod (0.55f + i * 0.137f, 1.0f), 0.58f, 0.96f, 1.0f); }

inline juce::ColourGradient vertical (juce::Colour top, juce::Colour bottom, juce::Rectangle<float> r)
{
    return { top, r.getX(), r.getY(), bottom, r.getX(), r.getBottom(), false };
}
// A rounded block with a soft top-to-bottom shade, used for steps, notes and clips.
inline void block (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c, float radius)
{
    g.setGradientFill (vertical (c.brighter (0.18f), c.darker (0.12f), r));
    g.fillRoundedRectangle (r, radius);
}
inline juce::Path chamfer (juce::Rectangle<float> r, float c)
{
    juce::Path p;
    p.startNewSubPath (r.getX() + c, r.getY()); p.lineTo (r.getRight() - c, r.getY()); p.lineTo (r.getRight(), r.getY() + c);
    p.lineTo (r.getRight(), r.getBottom() - c); p.lineTo (r.getRight() - c, r.getBottom()); p.lineTo (r.getX() + c, r.getBottom());
    p.lineTo (r.getX(), r.getBottom() - c); p.lineTo (r.getX(), r.getY() + c); p.closeSubPath();
    return p;
}
inline void glowStroke (juce::Graphics& g, const juce::Path& p, juce::Colour c, float width = 1.2f)
{
    if (glow)
    {
        g.setColour (c.withAlpha (0.10f)); g.strokePath (p, juce::PathStrokeType (width + 6.0f));
        g.setColour (c.withAlpha (0.22f)); g.strokePath (p, juce::PathStrokeType (width + 2.5f));
    }
    g.setColour (c); g.strokePath (p, juce::PathStrokeType (width));
}
// The angled, lit frame used by every window.
inline void frame (juce::Graphics& g, juce::Rectangle<float> r, float cut = 12.0f, juce::Colour fill = panel)
{
    const auto p = chamfer (r.reduced (3.5f), cut);
    g.setGradientFill (vertical (fill.brighter (0.08f), fill.darker (0.25f), r)); g.fillPath (p);
    glowStroke (g, p, accent.withAlpha (0.85f));
    juce::Path edge;    // brighter accents along two corners
    edge.startNewSubPath (r.getX() + 4, r.getY() + cut + 30); edge.lineTo (r.getX() + 4, r.getY() + cut + 4);
    edge.lineTo (r.getX() + cut + 4, r.getY() + 4); edge.lineTo (r.getX() + cut + 70, r.getY() + 4);
    edge.startNewSubPath (r.getRight() - 4, r.getBottom() - cut - 30); edge.lineTo (r.getRight() - 4, r.getBottom() - cut - 4);
    edge.lineTo (r.getRight() - cut - 4, r.getBottom() - 4); edge.lineTo (r.getRight() - cut - 70, r.getBottom() - 4);
    glowStroke (g, edge, accent2, 2.0f);
}
}

inline juce::Font uiFont (float size, bool bold = false) { return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain)); }

struct Look : juce::LookAndFeel_V4
{
    Look()
    {
        setColour (juce::ResizableWindow::backgroundColourId, col::panel);
        setColour (juce::DocumentWindow::textColourId, col::text);
        setColour (juce::TextButton::buttonColourId, col::raised);
        setColour (juce::TextButton::buttonOnColourId, col::accent);
        setColour (juce::TextButton::textColourOnId, col::dark);
        setColour (juce::TextButton::textColourOffId, col::text);
        setColour (juce::ComboBox::backgroundColourId, col::raised);
        setColour (juce::ComboBox::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::ComboBox::textColourId, col::text);
        setColour (juce::PopupMenu::backgroundColourId, col::raised);
        setColour (juce::PopupMenu::textColourId, col::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent);
        setColour (juce::PopupMenu::highlightedTextColourId, col::dark);
        setColour (juce::Slider::textBoxTextColourId, col::text);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::trackColourId, col::accent.withAlpha (0.25f));
        setColour (juce::Slider::backgroundColourId, col::dark);
        setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::ScrollBar::thumbColourId, col::line);
        setColour (juce::AlertWindow::backgroundColourId, col::panel);
        setColour (juce::TooltipWindow::backgroundColourId, col::raised);
        setColour (juce::TooltipWindow::textColourId, col::text);
    }
    int getDefaultScrollbarWidth() override { return 10; }
    juce::Font getTextButtonFont (juce::TextButton&, int h) override { return uiFont (juce::jmin (13.5f, h * 0.6f), true); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
        const float radius = juce::jmin (8.0f, r.getHeight() * 0.5f);
        const auto kind = b.getComponentID();
        auto fill = b.findColour (b.getToggleState() ? juce::TextButton::buttonOnColourId : juce::TextButton::buttonColourId);
        if (down) fill = fill.darker (0.2f); else if (over) fill = fill.brighter (0.12f);
        if (kind == "led")
        {
            const auto c = r.withSizeKeepingCentre (10, 10);
            if (b.getToggleState()) { g.setColour (col::green.withAlpha (0.25f)); g.fillEllipse (c.expanded (3)); }
            g.setColour (b.getToggleState() ? col::green : col::line); g.fillEllipse (c);
            return;
        }
        if (kind == "menu") { if (over || down) { g.setColour (col::accent.withAlpha (0.28f)); g.fillRect (r); } return; }
        if (kind == "channel")
        {
            const auto tint = juce::Colour::fromString (b.getProperties()["tint"].toString());
            const auto p = col::chamfer (r.reduced (2.0f), 5.0f);
            g.setGradientFill (col::vertical (tint.withMultipliedBrightness (over ? 0.62f : 0.48f), tint.withMultipliedBrightness (0.2f), r)); g.fillPath (p);
            col::glowStroke (g, p, tint);
            return;
        }
        if (kind == "arm")
        {
            const auto c = r.withSizeKeepingCentre (13.0f, 13.0f);
            g.setColour (b.getToggleState() ? juce::Colour (0xffff4f6a) : col::dark); g.fillEllipse (c);
            g.setColour (juce::Colour (0xffff4f6a)); g.drawEllipse (c, 1.4f);
            return;
        }
        if (kind == "close") { if (over) { g.setColour (col::accent2.withAlpha (0.8f)); g.fillRoundedRectangle (r, radius); } return; }
        if (kind != "play" && kind != "rec" && kind != "solo")
        {
            const auto p = col::chamfer (r.reduced (1.5f), 5.0f);
            g.setGradientFill (col::vertical (b.getToggleState() ? col::accent : fill.brighter (0.12f), b.getToggleState() ? col::accent.darker (0.6f) : fill.darker (0.3f), r));
            g.fillPath (p);
            col::glowStroke (g, p, b.getToggleState() || over ? col::accent2 : col::line.brighter (0.25f), 1.0f);
            return;
        }
        if (b.getToggleState() && kind != "play")
            g.setGradientFill (col::vertical (fill.brighter (0.15f), fill, r));
        else g.setColour (fill);
        g.fillRoundedRectangle (r, radius);
        g.setColour (juce::Colours::white.withAlpha (0.06f)); g.drawRoundedRectangle (r, radius, 1.0f);
        if (kind == "channel") { g.setColour (juce::Colour::fromString (b.getProperties()["tint"].toString())); g.fillRoundedRectangle (r.withWidth (4.0f).reduced (0, 4.0f).translated (4.0f, 0), 2.0f); }
    }
    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool down) override
    {
        const auto r = b.getLocalBounds().toFloat();
        const auto kind = b.getComponentID();
        juce::Path p;
        if (kind == "play")
        {
            const auto c = r.withSizeKeepingCentre (12, 14);
            p.addTriangle (c.getX() + 1, c.getY(), c.getRight() + 1, c.getCentreY(), c.getX() + 1, c.getBottom());
            g.setColour (b.getToggleState() ? col::dark : col::green); g.fillPath (p);
        }
        else if (kind == "rec")
        {
            g.setColour (b.getToggleState() ? juce::Colours::white : juce::Colour (0xffff4f6d));
            g.fillEllipse (r.withSizeKeepingCentre (13, 13));
        }
        else if (kind == "stop") { g.setColour (col::text); g.fillRoundedRectangle (r.withSizeKeepingCentre (12, 12), 2.5f); }
        else if (kind == "close")
        {
            const auto c = r.withSizeKeepingCentre (8, 8);
            g.setColour (over ? col::text : col::dim);
            g.drawLine ({ c.getTopLeft(), c.getBottomRight() }, 1.6f); g.drawLine ({ c.getBottomLeft(), c.getTopRight() }, 1.6f);
        }
        else if (kind == "menu") { g.setColour (col::text); g.setFont (uiFont (13.0f, true)); g.drawText (b.getButtonText(), r, juce::Justification::centred); }
        else if (kind == "mode")
        {
            const bool song = b.getButtonText() == "SONG";
            g.setFont (uiFont (10.5f, true));
            for (int i = 0; i < 2; ++i)
            {
                const auto row = juce::Rectangle<float> (4, 3 + i * (r.getHeight() - 6) * 0.5f, r.getWidth() - 8, (r.getHeight() - 6) * 0.5f);
                const bool on = (i == 1) == song;
                if (on) { g.setColour (col::accent); g.fillRoundedRectangle (row.reduced (1), 3); }
                g.setColour (on ? juce::Colours::white : col::dim); g.drawText (i == 0 ? "PAT" : "SONG", row, juce::Justification::centred);
            }
        }
        else if (kind.startsWith ("w_"))
        {
            const auto c = r.withSizeKeepingCentre (16, 16);
            g.setColour (b.getToggleState() ? juce::Colours::white : col::accent2);
            if (kind == "w_playlist") for (int i = 0; i < 3; ++i) g.fillRect (c.getX() + i * 3.0f, c.getY() + 1 + i * 5.5f, 9.0f, 3.5f);
            if (kind == "w_piano") { g.drawRect (c, 1.5f); for (int i = 1; i < 4; ++i) g.fillRect (c.getX() + i * 4.0f - 1.5f, c.getY(), 3.0f, 9.0f); }
            if (kind == "w_rack") for (int y = 0; y < 3; ++y) for (int x = 0; x < 3; ++x) g.fillRect (c.getX() + x * 6.0f, c.getY() + y * 6.0f, 4.0f, 4.0f);
            if (kind == "w_mixer") for (int i = 0; i < 3; ++i) { g.fillRect (c.getX() + 2 + i * 6.0f, c.getY(), 1.5f, 16.0f); g.fillRect (c.getX() + i * 6.0f, c.getY() + (i == 1 ? 3 : 9), 5.5f, 4.0f); }
        }
        else if (kind != "led" && kind != "arm") LookAndFeel_V4::drawButtonText (g, b, over, down);
    }
    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
    {
        const float r = juce::jmin (w, h) * 0.5f - 2.0f, cx = x + w * 0.5f, cy = y + h * 0.5f, a = a0 + pos * (a1 - a0);
        const float thick = juce::jlimit (2.5f, 5.0f, r * 0.17f), body = r - thick - 1.5f;
        const bool bipolar = s.getMinimum() < 0 && s.getMaximum() == -s.getMinimum();
        const juce::PathStrokeType stroke (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);
        juce::Path track, value;
        track.addCentredArc (cx, cy, r - thick * 0.5f, r - thick * 0.5f, 0, a0, a1, true);
        value.addCentredArc (cx, cy, r - thick * 0.5f, r - thick * 0.5f, 0, bipolar ? (a0 + a1) * 0.5f : a0, a, true);
        g.setColour (col::dark); g.strokePath (track, stroke);
        g.setGradientFill ({ col::accent, cx - r, cy, col::accent2, cx + r, cy, false }); g.strokePath (value, stroke);
        const juce::Rectangle<float> cap (cx - body, cy - body, body * 2, body * 2);
        g.setGradientFill (col::vertical (col::raised.brighter (0.22f), col::raised.darker (0.3f), cap)); g.fillEllipse (cap);
        g.setColour (col::text);
        g.drawLine (cx + std::sin (a) * body * 0.35f, cy - std::cos (a) * body * 0.35f, cx + std::sin (a) * body * 0.85f, cy - std::cos (a) * body * 0.85f, 2.0f);
    }
    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float min, float max,
                           juce::Slider::SliderStyle style, juce::Slider& s) override
    {
        if (style != juce::Slider::LinearVertical) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, min, max, style, s); return; }
        const float cx = x + w * 0.5f;
        g.setColour (col::dark); g.fillRoundedRectangle (cx - 2, (float) y, 4, (float) h, 2);
        g.setColour (col::accent.withAlpha (0.55f)); g.fillRoundedRectangle (cx - 2, pos, 4, (float) (y + h) - pos, 2);
        const juce::Rectangle<float> cap (cx - 11, pos - 8, 22, 16);
        g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (cap.translated (0, 2), 4);
        col::block (g, cap, juce::Colour (0xff8fb4dc), 3);
        col::glowStroke (g, col::chamfer (cap, 3.0f), col::accent2, 1.0f);
        g.setColour (col::dark); g.fillRect (cap.withSizeKeepingCentre (16, 2));
    }
};

inline void knob (juce::Slider& s, double lo, double hi, double val, const juce::String& tip)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
    s.setRange (lo, hi);
    s.setValue (val, juce::dontSendNotification);
    s.setDoubleClickReturnValue (true, val);
    s.setTooltip (tip);
}

//============================================================================== plugin windows
struct CuEditor : juce::Component, private juce::Timer
{
    CuPlugin& p;
    juce::OwnedArray<juce::Slider> sliders;
    juce::ComboBox box;
    juce::TextButton load { "Load sample..." };
    std::unique_ptr<juce::FileChooser> chooser;

    CuEditor (CuPlugin& pl) : p (pl)
    {
        const bool sel = p.choices.size() > 0;
        if (sel)
        {
            box.addItemList (p.choices, 1);
            box.setSelectedId (juce::roundToInt (p.v (0)) + 1, juce::dontSendNotification);
            box.onChange = [this] { *p.params[0] = (float) (box.getSelectedId() - 1); };
            addAndMakeVisible (box);
        }
        for (size_t i = sel ? 1 : 0; i < p.params.size(); ++i)
        {
            auto* prm = p.params[i];
            auto* s = sliders.add (new juce::Slider());
            auto r = prm->range;
            s->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 18);
            s->setNormalisableRange ({ r.start, r.end, 0.0, r.skew });
            s->setNumDecimalPlacesToDisplay (r.end > 100 ? 0 : 2);
            s->setValue (prm->get(), juce::dontSendNotification);
            s->setName (prm->paramID);
            s->onValueChange = [s, prm] { *prm = (float) s->getValue(); };
            addAndMakeVisible (s);
        }
        if (dynamic_cast<CuSampler*> (&p) != nullptr)
        {
            addAndMakeVisible (load);
            load.onClick = [this]
            {
                chooser = std::make_unique<juce::FileChooser> ("Load sample", juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
                CuEditor* self = this;   // MSVC: "this" is not usable in the capture below
                chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [safe = juce::Component::SafePointer<CuEditor> (self)] (const juce::FileChooser& fc)
                {
                    if (safe != nullptr && static_cast<CuSampler&> (safe->p).loadFile (fc.getResult())) safe->box.setSelectedId (1, juce::dontSendNotification);
                });
            };
        }
        setSize (juce::jmax (340, juce::jmin (4, sliders.size()) * 90 + 20), top() + ((sliders.size() + 3) / 4) * 112 + 10);
        startTimerHz (15);
    }
    int top() const { return 40 + (dynamic_cast<const CuEQ*> (&p) != nullptr ? 130 : 0) + (p.choices.size() > 0 ? 34 : 0); }
    void timerCallback() override { if (dynamic_cast<CuEQ*> (&p) != nullptr) repaint (10, 40, getWidth() - 20, 122); }
    void paint (juce::Graphics& g) override
    {
        g.setGradientFill (col::vertical (col::raised, col::dark, getLocalBounds().toFloat())); g.fillAll();
        g.setGradientFill ({ col::accent, 12.0f, 0, col::accent2, 130.0f, 0, false }); g.setFont (uiFont (21.0f, true));
        g.drawText (p.getName(), 12, 6, 200, 28, juce::Justification::centredLeft);
        g.setColour (col::dim); g.setFont (juce::FontOptions (12.0f));
        g.drawText ("checkup studios", 0, 6, getWidth() - 12, 28, juce::Justification::centredRight);
        if (auto* eq = dynamic_cast<CuEQ*> (&p))
        {
            const juce::Rectangle<float> r (10, 40, (float) getWidth() - 20, 122);
            g.setColour (col::dark); g.fillRoundedRectangle (r, 10.0f);
            g.setColour (col::line); g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
            juce::Path curve;
            for (int x = 0; x <= (int) r.getWidth(); x += 2)
            {
                const float y = r.getCentreY() - juce::jlimit (-24.0f, 24.0f, eq->responseDb (20.0 * std::pow (1000.0, x / r.getWidth()))) * r.getHeight() / 50.0f;
                if (x == 0) curve.startNewSubPath (r.getX(), y); else curve.lineTo (r.getX() + x, y);
            }
            juce::Path fill (curve);
            fill.lineTo (r.getRight(), r.getCentreY()); fill.lineTo (r.getX(), r.getCentreY()); fill.closeSubPath();
            g.setColour (col::teal.withAlpha (0.18f)); g.fillPath (fill);
            g.setColour (col::teal); g.strokePath (curve, juce::PathStrokeType (2.2f));
        }
        g.setColour (col::text); g.setFont (juce::FontOptions (12.0f));
        for (auto* s : sliders) g.drawText (s->getName(), s->getX(), s->getY() - 16, s->getWidth(), 14, juce::Justification::centred);
    }
    void resized() override
    {
        if (p.choices.size() > 0) box.setBounds (10, top() - 32, 160, 24);
        load.setBounds (180, top() - 32, 140, 24);
        for (int i = 0; i < sliders.size(); ++i) sliders[i]->setBounds (10 + (i % 4) * 90, top() + (i / 4) * 112 + 18, 80, 86);
    }
};

struct PluginWindow : juce::DocumentWindow
{
    std::function<void()> onClose;
    juce::AudioProcessor* proc;
    PluginWindow (juce::AudioProcessor& p, const juce::String& title)
        : DocumentWindow (title, col::dark, DocumentWindow::closeButton), proc (&p)
    {
        juce::Component* c = nullptr;
        if (auto* cu = dynamic_cast<CuPlugin*> (&p)) c = new CuEditor (*cu);
        else if (p.hasEditor()) c = p.createEditorIfNeeded();
        if (c == nullptr) { c = new juce::GenericAudioProcessorEditor (p); c->setSize (460, 500); }
        setUsingNativeTitleBar (true);
        setContentOwned (c, true);
        centreWithSize (getWidth(), getHeight());
        setVisible (true);
        setAlwaysOnTop (true);
    }
    ~PluginWindow() override { clearContentComponent(); }
    void closeButtonPressed() override { if (onClose) onClose(); }
};

//============================================================================== settings
struct Settings
{
    juce::File file;
    bool scanAtStartup = false, lowSpec = false, recordStereo = false, monitor = false;
    std::unique_ptr<juce::XmlElement> audio;   // chosen interface, inputs, outputs, buffer size
    void load (const juce::File& dir)
    {
        file = dir.getChildFile ("settings.xml");
        if (auto x = juce::parseXML (file))
        {
            scanAtStartup = x->getBoolAttribute ("scanAtStartup");
            lowSpec = x->getBoolAttribute ("lowSpec");
            recordStereo = x->getBoolAttribute ("recordStereo");
            monitor = x->getBoolAttribute ("monitor");
            if (auto* a = x->getChildByName ("DEVICESETUP")) audio = std::make_unique<juce::XmlElement> (*a);
        }
    }
    void save() const
    {
        juce::XmlElement x ("settings");
        x.setAttribute ("scanAtStartup", scanAtStartup);
        x.setAttribute ("lowSpec", lowSpec);
        x.setAttribute ("recordStereo", recordStereo);
        x.setAttribute ("monitor", monitor);
        if (audio != nullptr) x.addChildElement (new juce::XmlElement (*audio));
        x.writeTo (file);
    }
};

//============================================================================== shared state
struct Views;
struct App
{
    Engine engine;
    int selectedChannel = 0;   // channel id
    int selectedInsert = 0;
    juce::OwnedArray<PluginWindow> windows;
    std::function<void()> refresh = [] {};
    std::function<void (int)> showPianoRoll = [] (int) {};
    std::vector<std::pair<std::vector<Pattern>, std::vector<Clip>>> undo;

    std::function<void()> showMixer = [] {};
    std::function<juce::StringArray()> inputNames = [] { return juce::StringArray(); };
    std::function<juce::String()> deviceName = [] { return juce::String(); };
    std::function<void (int, int)> enableInputs = [] (int, int) {};
    // Choosing an input arms the track; (none) disarms it.
    void setInput (int insert, int left, int right)
    {
        {
            const juce::ScopedLock sl (engine.lock);
            auto& in = *engine.project.inserts[(size_t) insert];
            in.inL = left; in.inR = right; in.armed = left >= 0;
        }
        if (left >= 0) enableInputs (left, right);
        refresh();
    }
    Channel* addSoundChannel (const juce::File& f)
    {
        auto plug = engine.createPlug ("cu:cuSampler");
        if (! static_cast<CuSampler*> (plug.proc.get())->loadFile (f)) return nullptr;
        auto* c = engine.addChannel (f.getFileNameWithoutExtension(), std::move (plug));
        selectedChannel = c->id;
        refresh();
        return c;
    }
    // Puts a sound on an existing channel; a channel with another instrument is left alone.
    void loadSound (const juce::File& f, int channelId)
    {
        if (auto* c = engine.project.find (channelId))
            if (auto* sm = dynamic_cast<CuSampler*> (c->plug.proc.get()))
                if (sm->loadFile (f)) { c->name = f.getFileNameWithoutExtension(); closeEditor (sm); selectedChannel = channelId; refresh(); return; }
        addSoundChannel (f);
    }
    // Instruments become channels; effects go into the given slot, or the next free one.
    void addPlugin (const juce::String& id, const juce::String& label, bool instrument, int insert = -1, int slot = -1)
    {
        if (instrument) { selectedChannel = engine.addChannel (label, engine.createPlug (id, label))->id; refresh(); return; }
        const int i = juce::jlimit (0, (int) engine.project.inserts.size() - 1, insert < 0 ? selectedInsert : insert);
        auto& in = *engine.project.inserts[(size_t) i];
        if (slot < 0) for (int k = 0; k < kSlots && slot < 0; ++k) if (in.slots[k].id.isEmpty()) slot = k;
        if (slot < 0) return;
        selectedInsert = i;
        replace (in.slots[slot], engine.createPlug (id, label));
        showMixer();
    }

    //------------------------------------------------------------------ chain (vocal) presets
    juce::File presetFolder() const { return engine.host.dir.getChildFile ("Presets"); }
    static juce::StringArray factoryPresets() { return { "cu Vocal Clean", "cu Vocal Bright", "cu Vocal Rap", "cu Vocal Space", "cu Vocal Radio" }; }
    void setChain (int insert, std::vector<Plug> chain)
    {
        auto& in = *engine.project.inserts[(size_t) insert];
        for (int k = 0; k < kSlots; ++k) replace (in.slots[k], k < (int) chain.size() ? std::move (chain[(size_t) k]) : Plug());
    }
    void applyFactoryPreset (const juce::String& name, int insert)
    {
        std::vector<Plug> chain;
        auto fx = [this, &chain] (const char* plugin, std::initializer_list<float> values)
        {
            auto p = engine.createPlug (juce::String ("cu:") + plugin);
            int i = 0;
            for (float v : values) *static_cast<CuPlugin*> (p.proc.get())->params[(size_t) i++] = v;
            chain.push_back (std::move (p));
        };
        if (name == "cu Vocal Clean")  { fx ("cuGate", { -48, 2, 150 }); fx ("cuEQ", { 100, -8, 350, -3, 3000, 2, 10000, 3 }); fx ("cuCompressor", { -18, 3, 8, 120, 4 }); }
        if (name == "cu Vocal Bright") { fx ("cuEQ", { 120, -6, 400, -2, 4000, 3, 11000, 5 }); fx ("cuCompressor", { -22, 4, 5, 90, 6 }); fx ("cuLimiter", { 2, -1, 60 }); }
        if (name == "cu Vocal Rap")    { fx ("cuGate", { -45, 1, 100 }); fx ("cuEQ", { 90, -10, 300, -3, 3500, 3, 9000, 2 }); fx ("cuCompressor", { -24, 6, 3, 70, 7 }); fx ("cuLimiter", { 3, -0.5f, 50 }); }
        if (name == "cu Vocal Space")  { fx ("cuEQ", { 120, -6, 500, -2, 3000, 1, 9000, 2 }); fx ("cuCompressor", { -18, 3, 10, 150, 3 }); fx ("cuDelay", { 375, 0.25f, 1, 0.5f, 0.15f }); fx ("cuReverb", { 0.7f, 0.5f, 1, 0.2f, 0.9f }); }
        if (name == "cu Vocal Radio")  { fx ("cuFilter", { 2, 1800, 1.2f }); fx ("cuDistortion", { 0, 10, -6, 0.6f }); fx ("cuCompressor", { -20, 6, 3, 100, 6 }); }
        if (! chain.empty()) setChain (insert, std::move (chain));
    }
    bool saveChainPreset (int insert, const juce::String& name)
    {
        const auto clean = juce::File::createLegalFileName (name.trim());
        if (clean.isEmpty()) return false;
        juce::XmlElement root ("chain");
        {
            const juce::ScopedLock sl (engine.lock);
            auto& in = *engine.project.inserts[(size_t) insert];
            for (int k = 0; k < kSlots; ++k)
                if (in.slots[k].id.isNotEmpty()) Engine::writePlug (*root.createNewChildElement ("slot"), in.slots[k]);
        }
        presetFolder().createDirectory();
        return root.writeTo (presetFolder().getChildFile (clean + ".cuchain"));
    }
    void loadChainPreset (const juce::File& f, int insert)
    {
        auto root = juce::parseXML (f);
        if (root == nullptr || ! root->hasTagName ("chain")) return;
        std::vector<Plug> chain;
        for (auto* e : root->getChildIterator()) if ((int) chain.size() < kSlots) chain.push_back (engine.readPlug (*e));
        setChain (insert, std::move (chain));
    }

    void pushUndo()
    {
        undo.push_back ({ engine.project.patterns, engine.project.clips });
        if (undo.size() > 100) undo.erase (undo.begin());
    }
    void doUndo()
    {
        if (undo.empty()) return;
        { const juce::ScopedLock sl (engine.lock); engine.project.patterns = undo.back().first; engine.project.clips = undo.back().second; }
        undo.pop_back();
        refresh();
    }
    void openEditor (Plug& p)
    {
        if (p.proc == nullptr) return;
        for (auto* w : windows) if (w->proc == p.proc.get()) { w->toFront (true); return; }
        auto* w = windows.add (new PluginWindow (*p.proc, p.label));
        w->onClose = [this, w] { juce::MessageManager::callAsync ([this, safe = juce::Component::SafePointer<PluginWindow> (w)] { if (safe != nullptr) windows.removeObject (safe.getComponent()); }); };
    }
    void closeEditor (juce::AudioProcessor* p) { for (int i = windows.size(); --i >= 0;) if (windows[i]->proc == p) windows.remove (i); }
    // Swaps a plugin, making sure no window or audio callback still uses the old one.
    void replace (Plug& slot, Plug next)
    {
        closeEditor (slot.proc.get());
        { const juce::ScopedLock sl (engine.lock); std::swap (slot, next); }
        refresh();
    }
    void addPluginItems (juce::PopupMenu& m, bool instrument, std::function<void (const juce::String&, const juce::String&)> pick)
    {
        for (auto& n : instrument ? cuInstrumentNames() : cuEffectNames()) m.addItem (n, [pick, n] { pick ("cu:" + n, n); });
        juce::PopupMenu vst;
        for (auto& d : engine.host.list.getTypes())
            if (d.isInstrument == instrument)
            {
                const auto id = "vst3:" + d.createIdentifierString(), name = d.name;
                vst.addItem (name + "  (" + d.manufacturerName + ")", [pick, id, name] { pick (id, name); });
            }
        m.addSubMenu ("VST3", vst, vst.getNumItems() > 0);
    }
};

// A movable, resizable tool window inside the main window.
struct Panel : juce::Component
{
    juce::String title;
    juce::Component& content;
    juce::TextButton close { "x" };
    juce::ComponentDragger dragger;
    juce::ResizableCornerComponent corner;
    juce::ComponentBoundsConstrainer limits;

    Panel (const juce::String& t, juce::Component& c) : title (t), content (c), corner (this, &limits)
    {
        limits.setMinimumSize (300, 160);
        limits.setMinimumOnscreenAmounts (24, 80, 40, 80);
        addAndMakeVisible (content); addAndMakeVisible (close); addAndMakeVisible (corner);
        close.setComponentID ("close");
        close.onClick = [this] { setVisible (false); };
    }
    static constexpr int kHeader = 34;
    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        col::frame (g, r, 14.0f);
        juce::Path head;
        head.startNewSubPath (8, (float) kHeader); head.lineTo (r.getWidth() * 0.42f, (float) kHeader); head.lineTo (r.getWidth() * 0.42f + 14, 22);
        head.lineTo (r.getWidth() - 40, 22);
        col::glowStroke (g, head, col::accent.withAlpha (0.6f), 1.0f);
        g.setColour (col::text); g.setFont (uiFont (14.0f, true));
        g.drawText (title, 24, 3, getWidth() - 70, kHeader - 4, juce::Justification::centredLeft);
    }
    void moved() override { if (auto* p = getParentComponent()) p->repaint(); }
    void visibilityChanged() override { if (auto* p = getParentComponent()) p->repaint(); if (onToggle) onToggle(); }
    std::function<void()> onToggle;
    void resized() override
    {
        close.setBounds (getWidth() - 32, 6, 22, 22);
        content.setBounds (getLocalBounds().withTrimmedTop (kHeader + 2).reduced (10, 0).withTrimmedBottom (12));
        corner.setBounds (getWidth() - 14, getHeight() - 14, 14, 14);
        corner.toFront (false);
    }
    void mouseDown (const juce::MouseEvent& e) override { toFront (true); dragger.startDraggingComponent (this, e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (e.getMouseDownY() < kHeader) dragger.dragComponent (this, e, &limits); }
    void show() { setVisible (true); toFront (true); }
};

//============================================================================== channel rack
struct ChannelRack : juce::Component, juce::DragAndDropTarget, juce::FileDragAndDropTarget
{
    struct Row : juce::Component
    {
        App& app; int id;
        juce::TextButton led, name;
        juce::Slider pan, vol, route;
        static constexpr int kLeft = 292, kW = 24;
        int paintValue = -1;

        Row (App& a, Channel& c) : app (a), id (c.id)
        {
            led.setComponentID ("led");
            led.setClickingTogglesState (true);
            led.setColour (juce::TextButton::buttonOnColourId, col::green);
            led.setToggleState (! c.mute, juce::dontSendNotification);
            led.onClick = [this] { if (auto* ch = get()) ch->mute = ! led.getToggleState(); };
            knob (pan, -1, 1, c.pan, "Pan");
            knob (vol, 0, 1, c.vol, "Volume");
            pan.onValueChange = [this] { if (auto* ch = get()) ch->pan = (float) pan.getValue(); };
            vol.onValueChange = [this] { if (auto* ch = get()) ch->vol = (float) vol.getValue(); };
            route.setSliderStyle (juce::Slider::LinearBarVertical);
            route.setRange (0, (double) app.engine.project.inserts.size() - 1, 1);
            route.setValue (c.insert, juce::dontSendNotification);
            route.setTooltip ("Mixer insert (0 = master)");
            route.setSliderSnapsToMousePosition (false);
            route.onValueChange = [this] { if (auto* ch = get()) ch->insert = (int) route.getValue(); };
            name.setButtonText (c.name);
            name.setComponentID ("channel");
            name.getProperties().set ("tint", tintFor (c.id).toString());
            name.setTooltip ("Click: plugin window. Right-click: options");
            name.onClick = [this] { app.selectedChannel = id; if (auto* ch = get()) { app.engine.preview (id, 60); app.openEditor (ch->plug); } getParentComponent()->repaint(); };
            name.addMouseListener (this, false);
            for (auto* comp : { (juce::Component*) &led, (juce::Component*) &pan, (juce::Component*) &vol, (juce::Component*) &route, (juce::Component*) &name })
                addAndMakeVisible (comp);
        }
        Channel* get() { return app.engine.project.find (id); }
        static juce::Colour tintFor (int channel)
        {
            static const juce::uint32 c[] = { 0xff2e8bff, 0xff3f6bff, 0xff6a55ff, 0xff8a4dff, 0xffa948f0, 0xffcf45c8, 0xffe0459a, 0xff1fb6e8 };
            return juce::Colour (c[(channel - 1) & 7]);
        }
        void paintOverChildren (juce::Graphics& g) override     // a small picture of the instrument
        {
            auto* ch = get();
            if (ch == nullptr) return;
            const auto n = ch->name.toLowerCase();
            col::glowStroke (g, col::chamfer (route.getBounds().toFloat(), 4.0f), col::line.brighter (0.4f), 1.0f);
            const float x = (float) name.getRight() - 25, y = (float) name.getY() + 9;
            g.setColour (juce::Colours::white.withAlpha (0.9f));
            if (n.contains ("kick")) { g.drawEllipse (x, y, 15, 15, 1.6f); g.fillEllipse (x + 5, y + 5, 5, 5); }
            else if (n.contains ("snare") || n.contains ("clap") || n.contains ("rim")) { g.drawRoundedRectangle (x, y + 5, 16, 9, 3, 1.5f); g.drawLine (x + 1, y, x + 9, y + 5, 1.3f); g.drawLine (x + 15, y, x + 7, y + 5, 1.3f); }
            else if (n.contains ("hat") || n.contains ("cym") || n.contains ("perc")) { g.drawLine (x, y + 4, x + 16, y + 4, 2.0f); g.drawLine (x + 8, y + 4, x + 8, y + 15, 1.3f); g.drawLine (x + 3, y + 15, x + 13, y + 15, 1.3f); }
            else if (n.contains ("bass") || n.contains ("808")) { g.fillEllipse (x, y + 7, 9, 9); g.drawLine (x + 6, y + 10, x + 16, y, 2.2f); }
            else { g.drawRect (x, y + 2, 16.0f, 12.0f, 1.3f); for (int i = 1; i < 4; ++i) g.fillRect (x + i * 4.0f - 1, y + 2, 2.0f, 7.0f); }
        }
        void resized() override
        {
            led.setBounds (3, 10, 18, 18); pan.setBounds (24, 3, 32, 32); vol.setBounds (57, 3, 32, 32);
            route.setBounds (92, 6, 32, 26); name.setBounds (128, 2, 142, 34);
        }
        int steps() { return app.engine.pattern().bars * 16; }
        bool lit (int step)
        {
            const auto it = app.engine.pattern().notes.find (id);
            if (it == app.engine.pattern().notes.end()) return false;
            for (auto& n : it->second) if (n.start >= step * kStep && n.start < (step + 1) * kStep) return true;
            return false;
        }
        void paint (juce::Graphics& g) override
        {
            {
                const bool sel = app.selectedChannel == id;
                const juce::Rectangle<float> bar (kLeft - 14.0f, 5.0f, 6.0f, 28.0f);
                g.setColour (sel ? col::accent2 : col::line); g.fillRoundedRectangle (bar, 2.0f);
                if (sel) col::glowStroke (g, col::chamfer (bar, 2.0f), col::accent2, 1.0f);
            }
            const int now = app.engine.playing && ! app.engine.songMode ? (int) (app.engine.position / kStep) : -1;
            for (int st = 0; st < steps(); ++st)
            {
                const juce::Rectangle<float> r ((float) (kLeft + st * kW + (st / 4) * 3), 5.0f, kW - 5.0f, 28.0f);
                const bool on = lit (st);
                const bool second = (st / 4) % 2 != 0;
                const auto base = second ? col::plum : col::accent;
                if (on) { g.setColour (base.withAlpha (0.3f)); g.fillRoundedRectangle (r.expanded (2.5f), 5.0f); col::block (g, r, base.brighter (0.7f), 3.0f); }
                else col::block (g, r, base.withMultipliedSaturation (0.55f).withMultipliedBrightness (0.3f), 3.0f);
                g.setColour (on ? juce::Colours::white : base.withAlpha (0.55f)); g.drawRoundedRectangle (r, 3.0f, 1.0f);
                g.setColour (col::dark.withAlpha (0.6f)); g.fillRect (r.getCentreX() - 3, r.getY() + 4, 6.0f, 2.0f);
                if (st == now) { g.setColour (col::green); g.drawRoundedRectangle (r.expanded (1.5f), 4.0f, 2.0f); }
            }
        }
        int stepAt (int x)
        {
            for (int s = 0; s < steps(); ++s) { const int l = kLeft + s * kW + (s / 4) * 3; if (x >= l && x < l + kW) return s; }
            return -1;
        }
        void apply (int s)
        {
            if (s < 0) return;
            const juce::ScopedLock sl (app.engine.lock);
            auto& v = app.engine.pattern().notes[id];
            if (paintValue == 1 && ! lit (s)) v.push_back ({ s * kStep, kStep, 60, 0.8f });
            if (paintValue == 0) v.erase (std::remove_if (v.begin(), v.end(), [s] (const Note& n) { return n.start >= s * kStep && n.start < (s + 1) * kStep; }), v.end());
            repaint();
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.eventComponent == &name) { if (e.mods.isPopupMenu()) menu(); return; }
            const int s = stepAt (e.x);
            if (s < 0) return;
            app.pushUndo();
            app.selectedChannel = id;
            paintValue = e.mods.isPopupMenu() ? 0 : 1;     // left paints, right erases
            apply (s);
        }
        void mouseDrag (const juce::MouseEvent& e) override { if (e.eventComponent == this && paintValue >= 0) apply (stepAt (e.x)); }
        void mouseUp (const juce::MouseEvent&) override { paintValue = -1; }
        void menu()
        {
            auto* a = &app; const int cid = id;
            juce::PopupMenu m, rep;
            m.addItem ("Piano roll", [a, cid] { a->showPianoRoll (cid); });
            a->addPluginItems (rep, true, [a, cid] (const juce::String& pid, const juce::String& label)
            {
                if (auto* ch = a->engine.project.find (cid)) a->replace (ch->plug, a->engine.createPlug (pid, label));
            });
            m.addSubMenu ("Replace instrument", rep);
            m.addItem ("Rename...", [a, cid]
            {
                auto* w = new juce::AlertWindow ("Rename channel", {}, juce::MessageBoxIconType::NoIcon);
                if (auto* ch = a->engine.project.find (cid)) w->addTextEditor ("n", ch->name);
                w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey));
                w->enterModalState (true, juce::ModalCallbackFunction::create ([a, cid, w] (int r)
                {
                    if (auto* ch = a->engine.project.find (cid)) if (r == 1) ch->name = w->getTextEditorContents ("n");
                    a->refresh();
                }), true);
            });
            m.addItem ("Delete channel", [a, cid]
            {
                auto& v = a->engine.project.channels;
                for (size_t i = 0; i < v.size(); ++i)
                    if (v[i]->id == cid)
                    {
                        a->closeEditor (v[i]->plug.proc.get());
                        { const juce::ScopedLock sl (a->engine.lock); v.erase (v.begin() + (long) i); }
                        break;
                    }
                juce::MessageManager::callAsync ([a] { a->refresh(); });
            });
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&name));
        }
    };

    App& app;
    juce::Viewport view;
    juce::Component list;
    juce::OwnedArray<Row> rows;
    juce::TextButton add { "+ Add channel" };

    ChannelRack (App& a) : app (a)
    {
        view.setViewedComponent (&list, false);
        addAndMakeVisible (view); addAndMakeVisible (add);
        add.onClick = [this]
        {
            juce::PopupMenu m;
            app.addPluginItems (m, true, [this] (const juce::String& id, const juce::String& label)
            {
                app.selectedChannel = app.engine.addChannel (label, app.engine.createPlug (id, label))->id;
                app.refresh();
            });
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&add));
        };
    }
    // ---- drag sounds and plugins straight onto the rack
    bool dragging = false;
    int channelAt (juce::Point<int> p)
    {
        for (auto* r : rows) if (r->getScreenBounds().contains (localPointToGlobal (p))) return r->id;
        return 0;
    }
    bool isInterestedInDragSource (const SourceDetails& d) override { const auto t = d.description.toString(); return t.startsWith ("file:") || t.startsWith ("inst:"); }
    void itemDragEnter (const SourceDetails&) override { dragging = true; repaint(); }
    void itemDragExit (const SourceDetails&) override  { dragging = false; repaint(); }
    void itemDropped (const SourceDetails& d) override
    {
        dragging = false; repaint();
        const auto t = d.description.toString();
        if (t.startsWith ("file:")) app.loadSound (juce::File (t.substring (5)), channelAt (d.localPosition));
        else app.addPlugin (t.substring (5).upToFirstOccurrenceOf ("|", false, false), t.fromFirstOccurrenceOf ("|", false, false), true);
    }
    static bool isSound (const juce::String& f) { return juce::File (f).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3"); }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return isSound (f[0]); }
    void filesDropped (const juce::StringArray& f, int x, int y) override
    {
        if (f.size() == 1) app.loadSound (juce::File (f[0]), channelAt ({ x, y }));
        else for (auto& one : f) if (isSound (one)) app.addSoundChannel (juce::File (one));
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (col::dim); g.setFont (uiFont (12.0f));
        g.drawText ("Drag sounds here", 150, getHeight() - 28, getWidth() - 160, 24, juce::Justification::centredRight);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (dragging) col::glowStroke (g, col::chamfer (getLocalBounds().toFloat().reduced (4), 8.0f), col::accent2, 2.0f);
    }
    void rebuild()
    {
        rows.clear();
        for (auto& c : app.engine.project.channels) list.addAndMakeVisible (rows.add (new Row (app, *c)));
        resized();
    }
    void resized() override
    {
        add.setBounds (6, getHeight() - 28, 130, 24);
        view.setBounds (0, 0, getWidth(), getHeight() - 32);
        const int steps = app.engine.pattern().bars * 16;
        const int w = juce::jmax (view.getWidth() - 10, Row::kLeft + steps * Row::kW + (steps / 4) * 3 + 8);
        list.setSize (w, rows.size() * 40 + 4);
        for (int i = 0; i < rows.size(); ++i) rows[i]->setBounds (0, 2 + i * 40, w, 38);
    }
};

//============================================================================== piano roll
struct PianoRoll : juce::Component
{
    static constexpr int kKeys = 54, kH = 14, kVel = 56;
    struct Grid : juce::Component
    {
        PianoRoll& r; int drag = -1; bool sizing = false; int grabDx = 0;
        Grid (PianoRoll& o) : r (o) { setOpaque (true); }
        int drawnHead = 0;
        void movePlayhead()
        {
            const int x = xOf ((int) r.app.engine.position);
            repaint (drawnHead - 1, 0, 4, getHeight()); repaint (x - 1, 0, 4, getHeight());
            drawnHead = x;
        }
        std::vector<Note>& notes() { return r.app.engine.pattern().notes[r.app.selectedChannel]; }
        int xOf (int tick) const { return kKeys + (int) (tick * r.zoom); }
        int tickOf (int x) const { return juce::jmax (0, (int) ((x - kKeys) / r.zoom)); }
        static int yOf (int key) { return (127 - key) * kH; }
        int hit (juce::Point<int> p)
        {
            auto& v = notes();
            for (int i = (int) v.size(); --i >= 0;)
                if (juce::Rectangle<int> (xOf (v[(size_t) i].start), yOf (v[(size_t) i].key), juce::jmax (4, (int) (v[(size_t) i].len * r.zoom)), kH).contains (p)) return i;
            return -1;
        }
        void paint (juce::Graphics& g) override
        {
            const auto clip = g.getClipBounds();
            const int keyX = r.view.getViewPositionX();
            for (int key = 0; key < 128; ++key)
            {
                const int y = yOf (key);
                if (y > clip.getBottom() || y + kH < clip.getY()) continue;
                const bool black = juce::MidiMessage::isMidiNoteBlack (key);
                g.setColour (black ? col::dark : col::panel.brighter (0.03f)); g.fillRect (0, y, getWidth(), kH);
                g.setColour (col::bg); g.drawHorizontalLine (y + kH - 1, 0.0f, (float) getWidth());
            }
            for (int t = 0; xOf (t) < getWidth(); t += kStep)
            {
                g.setColour (t % kBar == 0 ? col::dim : t % kPPQ == 0 ? col::line : col::line.withAlpha (0.35f));
                g.drawVerticalLine (xOf (t), (float) clip.getY(), (float) clip.getBottom());
            }
            for (auto& n : notes())
            {
                const juce::Rectangle<float> b ((float) xOf (n.start), (float) yOf (n.key) + 1, juce::jmax (4.0f, n.len * r.zoom - 1), kH - 2.0f);
                col::block (g, b, col::forIndex (r.app.selectedChannel).withMultipliedBrightness (0.55f + 0.45f * n.vel), 4.0f);
                if (b.getWidth() > 30) { g.setColour (col::dark); g.setFont (uiFont (10.0f, true)); g.drawText (juce::MidiMessage::getMidiNoteName (n.key, true, true, 5), b.reduced (4, 0), juce::Justification::centredLeft); }
            }
            if (r.app.engine.playing && ! r.app.engine.songMode)
            {
                g.setColour (col::accent); g.fillRect (xOf ((int) r.app.engine.position), clip.getY(), 2, clip.getHeight());
            }
            for (int key = 0; key < 128; ++key)     // keyboard stays pinned to the left
            {
                const int y = yOf (key);
                if (y > clip.getBottom() || y + kH < clip.getY()) continue;
                const bool black = juce::MidiMessage::isMidiNoteBlack (key);
                g.setColour (black ? juce::Colour (0xff3a4050) : juce::Colour (0xffdfe3ee)); g.fillRoundedRectangle ((float) keyX, (float) y, kKeys - 3.0f, kH - 1.0f, 3.0f);
                if (key % 12 == 0) { g.setColour (juce::Colours::black); g.setFont (10.0f); g.drawText ("C" + juce::String (key / 12), keyX, y, kKeys - 6, kH, juce::Justification::centredRight); }
            }
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            drag = -1;
            if (r.app.engine.project.find (r.app.selectedChannel) == nullptr) return;
            if (e.x < r.view.getViewPositionX() + kKeys) { r.app.engine.preview (r.app.selectedChannel, juce::jlimit (0, 127, 127 - e.y / kH)); return; }
            r.app.pushUndo();
            const juce::ScopedLock sl (r.app.engine.lock);
            int i = hit (e.getPosition());
            if (e.mods.isPopupMenu()) { if (i >= 0) notes().erase (notes().begin() + i); r.changed(); return; }
            if (i < 0)
            {
                const int key = juce::jlimit (0, 127, 127 - e.y / kH);
                notes().push_back ({ (tickOf (e.x) / r.snap()) * r.snap(), r.lastLen, key, 0.8f });
                i = (int) notes().size() - 1;
                r.app.engine.preview (r.app.selectedChannel, key);
            }
            drag = i;
            const auto& n = notes()[(size_t) i];
            sizing = e.x > xOf (n.start + n.len) - 7 && e.x > xOf (n.start) + 6;
            grabDx = tickOf (e.x) - n.start;
            r.changed();
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            const juce::ScopedLock sl (r.app.engine.lock);
            if (e.mods.isPopupMenu()) { const int i = hit (e.getPosition()); if (i >= 0) { notes().erase (notes().begin() + i); r.changed(); } return; }
            if (drag < 0 || drag >= (int) notes().size()) return;
            auto& n = notes()[(size_t) drag];
            if (sizing) n.len = r.lastLen = juce::jmax (r.snap(), ((tickOf (e.x) - n.start + r.snap() / 2) / r.snap()) * r.snap());
            else
            {
                n.start = (juce::jmax (0, tickOf (e.x) - grabDx + r.snap() / 2) / r.snap()) * r.snap();
                n.key = juce::jlimit (0, 127, 127 - e.y / kH);
            }
            r.changed();
        }
        void mouseUp (const juce::MouseEvent&) override { drag = -1; }
    };
    struct Velocity : juce::Component
    {
        PianoRoll& r;
        Velocity (PianoRoll& o) : r (o) {}
        void paint (juce::Graphics& g) override
        {
            g.fillAll (col::dark);
            g.setColour (col::dim); g.setFont (11.0f); g.drawText ("Velocity", 2, 0, kKeys, getHeight(), juce::Justification::centred);
            g.reduceClipRegion (kKeys, 0, getWidth() - kKeys, getHeight());
            for (auto& n : r.grid.notes())
            {
                const int x = r.grid.xOf (n.start) - r.view.getViewPositionX();
                g.setColour (col::green); g.fillRect (x, getHeight() - (int) (n.vel * (getHeight() - 4)), 3, getHeight()); g.fillEllipse ((float) x - 2, getHeight() - n.vel * (getHeight() - 4) - 3, 7, 7);
            }
        }
        void mouseDown (const juce::MouseEvent& e) override { r.app.pushUndo(); mouseDrag (e); }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            const juce::ScopedLock sl (r.app.engine.lock);
            for (auto& n : r.grid.notes())
                if (std::abs (r.grid.xOf (n.start) - r.view.getViewPositionX() - e.x) < 5)
                    n.vel = juce::jlimit (0.05f, 1.0f, 1.0f - (float) e.y / getHeight());
            r.changed();
        }
    };
    struct View : juce::Viewport
    {
        std::function<void()> moved;
        void visibleAreaChanged (const juce::Rectangle<int>&) override { if (auto* c = getViewedComponent()) c->repaint(); if (moved) moved(); }
    };

    App& app;
    View view;
    Grid grid { *this };
    Velocity vel { *this };
    juce::ComboBox channel, snapBox;
    float zoom = 1.0f; int lastLen = kStep;

    PianoRoll (App& a) : app (a)
    {
        view.setViewedComponent (&grid, false);
        view.moved = [this] { vel.repaint(); };
        for (auto* c : { (juce::Component*) &view, (juce::Component*) &vel, (juce::Component*) &channel, (juce::Component*) &snapBox }) addAndMakeVisible (c);
        snapBox.addItem ("Snap: step", kStep); snapBox.addItem ("Snap: 1/2 step", kStep / 2); snapBox.addItem ("Snap: beat", kPPQ); snapBox.addItem ("Snap: bar", kBar); snapBox.addItem ("Snap: off", 1);
        snapBox.setSelectedId (kStep);
        channel.onChange = [this] { app.selectedChannel = channel.getSelectedId(); changed(); };
    }
    int snap() const { return juce::jmax (1, snapBox.getSelectedId()); }
    void changed() { resizeGrid(); grid.repaint(); vel.repaint(); }
    void rebuild()
    {
        channel.clear (juce::dontSendNotification);
        for (auto& c : app.engine.project.channels) channel.addItem (c->name, c->id);
        if (app.engine.project.find (app.selectedChannel) == nullptr && ! app.engine.project.channels.empty()) app.selectedChannel = app.engine.project.channels.front()->id;
        channel.setSelectedId (app.selectedChannel, juce::dontSendNotification);
        changed();
        centreOnNotes();
    }
    void centreOnNotes()
    {
        auto& v = grid.notes();
        int key = 66;
        if (! v.empty())
        {
            int lo = 127, hi = 0;
            for (auto& n : v) { lo = juce::jmin (lo, n.key); hi = juce::jmax (hi, n.key); }
            key = (lo + hi) / 2;
        }
        view.setViewPosition (0, juce::jmax (0, Grid::yOf (key) - view.getHeight() / 2));
    }
    void resizeGrid()
    {
        int end = app.engine.pattern().bars * kBar;
        for (auto& n : grid.notes()) end = juce::jmax (end, n.start + n.len);
        // FL-style: the pattern grows as you write past its end
        const int bars = juce::jmax (1, (end + kBar - 1) / kBar);
        if (bars > app.engine.pattern().bars) app.engine.pattern().bars = bars;
        grid.setSize (kKeys + (int) ((end + kBar * 2) * zoom), 128 * kH);
    }
    void resized() override
    {
        channel.setBounds (4, 2, 180, 22); snapBox.setBounds (190, 2, 130, 22);
        view.setBounds (0, 26, getWidth(), getHeight() - 26 - kVel);
        vel.setBounds (0, getHeight() - kVel, getWidth() - 14, kVel);
        resizeGrid();
        centreOnNotes();
    }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (e.mods.isCommandDown()) { zoom = juce::jlimit (0.25f, 4.0f, zoom * (w.deltaY > 0 ? 1.15f : 0.87f)); changed(); }
    }
};

//============================================================================== playlist
struct Playlist : juce::Component
{
    static constexpr int kHead = 92, kRuler = 24, kTrack = 34, kTracks = 32, kPick = 112;
    struct Grid : juce::Component, juce::FileDragAndDropTarget, juce::DragAndDropTarget
    {
        Playlist& p; int drag = -1; bool sizing = false; int grab = 0;
        Grid (Playlist& o) : p (o) { setOpaque (true); }
        int drawnHead = 0;
        void movePlayhead()
        {
            const int x = xOf ((int) p.app.engine.position);
            repaint (drawnHead - 1, 0, 4, getHeight()); repaint (x - 1, 0, 4, getHeight());
            drawnHead = x;
        }
        int xOf (int t) const { return kHead + (int) (t * p.zoom); }
        int tickOf (int x) const { return juce::jmax (0, (int) ((x - kHead) / p.zoom)); }
        juce::Rectangle<int> boundsOf (const Clip& c) const { return { xOf (c.start), kRuler + c.track * kTrack + 1, juce::jmax (6, (int) (c.len * p.zoom)), kTrack - 2 }; }
        int hit (juce::Point<int> pt)
        {
            auto& v = p.app.engine.project.clips;
            for (int i = (int) v.size(); --i >= 0;) if (boundsOf (v[(size_t) i]).contains (pt)) return i;
            return -1;
        }
        void paint (juce::Graphics& g) override
        {
            g.fillAll (col::dark);
            const auto clip = g.getClipBounds();
            const int top = p.view.getViewPositionY(), left = p.view.getViewPositionX();
            for (int t = 0; xOf (t) < getWidth(); t += kPPQ)
            {
                g.setColour (t % kBar == 0 ? col::line : col::line.withAlpha (0.35f));
                g.drawVerticalLine (xOf (t), (float) clip.getY(), (float) clip.getBottom());
            }
            g.setColour (col::bg);
            for (int i = 0; i <= kTracks; ++i) g.drawHorizontalLine (kRuler + i * kTrack, 0.0f, (float) getWidth());
            auto& pr = p.app.engine.project;
            for (auto& c : pr.clips)
            {
                const auto b = boundsOf (c);
                const bool audio = c.file.isNotEmpty();
                const auto colour = audio ? col::teal : col::forIndex (c.pattern);
                const auto card = b.toFloat().reduced (1.0f, 0.5f);
                g.setColour (colour.withAlpha (0.28f)); g.fillRoundedRectangle (card, 6.0f);
                juce::Path cap; cap.addRoundedRectangle (card.getX(), card.getY(), card.getWidth(), 12.0f, 6.0f, 6.0f, true, true, false, false);
                g.setColour (colour); g.fillPath (cap);
                g.drawRoundedRectangle (card, 6.0f, 1.0f);
                g.setColour (juce::Colours::black); g.setFont (11.0f);
                g.drawText (audio ? juce::File::createLegalFileName (c.file.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false))
                                  : c.pattern < (int) pr.patterns.size() ? pr.patterns[(size_t) c.pattern].name : juce::String(), b.withHeight (12).reduced (3, 0), juce::Justification::centredLeft);
                const auto body = b.withTrimmedTop (13);
                g.setColour (juce::Colours::white.withAlpha (0.8f));
                if (audio && c.audio != nullptr)
                {
                    const double perTick = 60.0 / (pr.bpm * kPPQ) * c.audio->rate;
                    for (int x = juce::jmax (b.getX(), clip.getX()); x < juce::jmin (b.getRight(), clip.getRight()); ++x)
                    {
                        const int s = (int) ((x - b.getX()) / p.zoom * perTick);
                        if (s >= c.audio->buf.getNumSamples()) break;
                        const float m = c.audio->buf.getMagnitude (0, s, juce::jmin ((int) (perTick / p.zoom) + 1, c.audio->buf.getNumSamples() - s));
                        g.drawVerticalLine (x, body.getCentreY() - m * body.getHeight() * 0.5f, body.getCentreY() + m * body.getHeight() * 0.5f + 1);
                    }
                }
                else if (c.pattern < (int) pr.patterns.size())
                    for (auto& kv : pr.patterns[(size_t) c.pattern].notes)
                        for (auto& n : kv.second)
                            if (n.start < c.len) g.fillRect (xOf (c.start + n.start), body.getBottom() - 1 - (n.key % 24) * body.getHeight() / 24, juce::jmax (2, (int) (n.len * p.zoom) - 1), 2);
            }
            g.setColour (col::panel); g.fillRect (left, clip.getY(), kHead, clip.getHeight());
            g.setColour (col::text); g.setFont (12.0f);
            for (int i = 0; i < kTracks; ++i)
            {
                g.setColour (col::text); g.drawText ("Track " + juce::String (i + 1), left + 10, kRuler + i * kTrack, kHead - 30, kTrack, juce::Justification::centredLeft);
                const bool muted = (pr.mutedTracks & (1u << i)) != 0;
                g.setColour (muted ? col::line : col::accent2); g.fillEllipse (left + kHead - 17.0f, kRuler + i * kTrack + 9.0f, 8.0f, 8.0f);
                g.setColour (col::line); g.drawEllipse (left + kHead - 19.0f, kRuler + i * kTrack + 7.0f, 12.0f, 12.0f, 1.0f);
                g.drawHorizontalLine (kRuler + i * kTrack, (float) left, (float) (left + kHead));
            }
            g.setColour (col::raised); g.fillRect (0, top, getWidth(), kRuler);
            g.setColour (col::dim); g.setFont (11.0f);
            for (int bar = 0; xOf (bar * kBar) < getWidth(); ++bar) g.drawText (juce::String (bar + 1), xOf (bar * kBar) + 2, top, 30, kRuler, juce::Justification::centredLeft);
            if (p.app.engine.songMode) { g.setColour (col::accent); g.fillRect (xOf ((int) p.app.engine.position), top, 2, getHeight()); }
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            drag = -1;
            auto& eng = p.app.engine;
            if (e.y < p.view.getViewPositionY() + kRuler) { eng.seek (tickOf (e.x)); repaint(); return; }
            if (e.x < p.view.getViewPositionX() + kHead)    // the track light mutes the track
            {
                const int track = (e.y - kRuler) / kTrack;
                if (track >= 0 && track < kTracks) { const juce::ScopedLock sl (eng.lock); eng.project.mutedTracks ^= (1u << track); }
                repaint();
                return;
            }
            p.app.pushUndo();
            const juce::ScopedLock sl (eng.lock);
            auto& v = eng.project.clips;
            int i = hit (e.getPosition());
            if (e.mods.isPopupMenu()) { if (i >= 0) v.erase (v.begin() + i); p.changed(); return; }
            if (i < 0)
            {
                const int track = (e.y - kRuler) / kTrack;
                if (track >= kTracks) return;
                v.push_back ({ track, (tickOf (e.x) / kBar) * kBar, eng.pattern().bars * kBar, eng.currentPattern, {}, {} });
                i = (int) v.size() - 1;
            }
            drag = i;
            sizing = e.x > boundsOf (v[(size_t) i]).getRight() - 7;
            grab = tickOf (e.x) - v[(size_t) i].start;
            p.changed();
        }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            const juce::ScopedLock sl (p.app.engine.lock);
            auto& v = p.app.engine.project.clips;
            if (e.mods.isPopupMenu()) { const int i = hit (e.getPosition()); if (i >= 0) { v.erase (v.begin() + i); p.changed(); } return; }
            if (drag < 0 || drag >= (int) v.size()) return;
            auto& c = v[(size_t) drag];
            const int q = e.mods.isAltDown() ? 1 : kPPQ;
            if (sizing) c.len = juce::jmax (kPPQ, ((tickOf (e.x) - c.start + q / 2) / q) * q);
            else
            {
                c.start = (juce::jmax (0, tickOf (e.x) - grab + q / 2) / q) * q;
                c.track = juce::jlimit (0, kTracks - 1, (e.y - kRuler) / kTrack);
            }
            p.changed();
        }
        void mouseUp (const juce::MouseEvent&) override { drag = -1; }
        bool isInterestedInFileDrag (const juce::StringArray& f) override { return juce::File (f[0]).hasFileExtension ("wav;aif;aiff;flac;ogg;mp3"); }
        bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("file:"); }
        void itemDropped (const SourceDetails& d) override
        {
            filesDropped ({ d.description.toString().substring (5) }, d.localPosition.x, d.localPosition.y);
        }
        void filesDropped (const juce::StringArray& files, int x, int y) override
        {
            const juce::File f (files[0]);
            auto a = loadAudio (f);
            if (a == nullptr) return;
            auto& eng = p.app.engine;
            p.app.pushUndo();
            const int len = juce::jmax (kStep, (int) (a->buf.getNumSamples() / a->rate * eng.project.bpm / 60.0 * kPPQ));
            const juce::ScopedLock sl (eng.lock);
            eng.project.clips.push_back ({ juce::jlimit (0, kTracks - 1, (y - kRuler) / kTrack), (tickOf (x) / kPPQ) * kPPQ, len, 0, f.getFullPathName(), a });
            p.changed();
        }
    };

    struct Picker : juce::Component
    {
        App& app;
        Picker (App& a) : app (a) {}
        void paint (juce::Graphics& g) override
        {
            g.fillAll (col::dark);
            auto& pats = app.engine.project.patterns;
            for (int i = 0; i < (int) pats.size(); ++i)
            {
                const juce::Rectangle<float> r (3.0f, 3.0f + i * 27.0f, getWidth() - 8.0f, 23.0f);
                const bool sel = i == app.engine.currentPattern;
                g.setColour (sel ? col::accent.withAlpha (0.45f) : col::raised); g.fillPath (col::chamfer (r, 4.0f));
                if (sel) col::glowStroke (g, col::chamfer (r, 4.0f), col::accent2, 1.0f);
                g.setColour (col::text); g.setFont (uiFont (12.5f));
                g.drawText (pats[(size_t) i].name, r.reduced (8, 0), juce::Justification::centredLeft);
            }
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            const int i = (e.y - 3) / 27;
            if (i >= 0 && i < (int) app.engine.project.patterns.size()) { app.engine.currentPattern = i; app.refresh(); }
        }
    };
    App& app;
    Picker picker { app };
    PianoRoll::View view;
    Grid grid { *this };
    float zoom = 0.16f;
    Playlist (App& a) : app (a) { view.setViewedComponent (&grid, false); addAndMakeVisible (view); addAndMakeVisible (picker); }
    void changed()
    {
        const int end = juce::jmax (app.engine.project.songLength(), 32 * kBar) + 8 * kBar;
        grid.setSize (kHead + (int) (end * zoom), kRuler + kTracks * kTrack);
        grid.repaint();
        picker.repaint();
    }
    void resized() override { picker.setBounds (0, 0, kPick, getHeight()); view.setBounds (getLocalBounds().withTrimmedLeft (kPick + 4)); changed(); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (e.mods.isCommandDown()) { zoom = juce::jlimit (0.03f, 1.5f, zoom * (w.deltaY > 0 ? 1.15f : 0.87f)); changed(); }
    }
};

//============================================================================== mixer
struct Mixer : juce::Component, juce::DragAndDropTarget
{
    struct Strip : juce::Component
    {
        App& app; int index;
        juce::Slider fader, pan;
        juce::TextButton mute, solo { "S" }, arm;
        std::function<void()> selected;
        int drawn[2] = { -1, -1 };
        Strip (App& a, int i) : app (a), index (i)
        {
            auto& in = ins();
            fader.setSliderStyle (juce::Slider::LinearVertical);
            fader.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
            fader.setRange (0, 1); fader.setValue (in.vol, juce::dontSendNotification); fader.setDoubleClickReturnValue (true, 0.8);
            knob (pan, -1, 1, in.pan, "Pan");
            fader.onValueChange = [this] { ins().vol = (float) fader.getValue(); };
            pan.onValueChange = [this] { ins().pan = (float) pan.getValue(); };
            mute.setComponentID ("led"); solo.setComponentID ("solo");
            mute.setTooltip ("Track on/off"); solo.setTooltip ("Solo");
            mute.setClickingTogglesState (true); solo.setClickingTogglesState (true);
            mute.setToggleState (! in.mute, juce::dontSendNotification); solo.setToggleState (in.solo, juce::dontSendNotification);
            mute.onClick = [this] { ins().mute = ! mute.getToggleState(); };
            solo.onClick = [this] { ins().solo = solo.getToggleState(); };
            addAndMakeVisible (fader); addAndMakeVisible (pan); addAndMakeVisible (mute);
            if (i > 0) addAndMakeVisible (solo);
            arm.setComponentID ("arm"); arm.setTooltip ("Arm for recording");
            arm.setClickingTogglesState (true);
            arm.setToggleState (in.armed, juce::dontSendNotification);
            arm.onClick = [this] { ins().armed = arm.getToggleState(); };
            addChildComponent (arm);
            arm.setVisible (in.inL >= 0);
            fader.addMouseListener (this, false);
        }
        Insert& ins() { return *app.engine.project.inserts[(size_t) index]; }
        int nameHeight() const { return juce::jlimit (50, 110, getHeight() / 3); }
        juce::Rectangle<int> meterArea() const { return { getWidth() - 20, 38, 15, nameHeight() }; }
        void mouseDown (const juce::MouseEvent&) override
        {
            app.selectedInsert = index;    // no rebuild here: the fader may be mid-drag
            if (selected) selected();
        }
        void updateMeter()
        {
            bool changed = false;
            for (int ch = 0; ch < 2; ++ch)
            {
                const int level = (int) (200.0f * juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (ins().peak[ch], -60.0f) + 60.0f) / 60.0f));
                changed = changed || level != drawn[ch];
                drawn[ch] = level;
            }
            if (changed) repaint (meterArea());
        }
        void paint (juce::Graphics& g) override
        {
            const bool sel = app.selectedInsert == index;
            const auto card = getLocalBounds().toFloat().reduced (1.5f);
            const auto tint = index == 0 ? col::accent2 : (index % 8 < 4 ? col::accent : col::plum);
            g.setGradientFill (col::vertical (sel ? col::raised.brighter (0.25f) : col::raised, col::dark, card)); g.fillRect (card);
            g.setColour (tint.withAlpha (0.35f)); g.fillRect (card.withHeight (32.0f));
            g.setColour (col::text); g.setFont (uiFont (13.0f, true));
            g.drawText (index == 0 ? juce::String ("M") : juce::String (index), 0, 4, getWidth(), 26, juce::Justification::centred);
            {
                juce::Graphics::ScopedSaveState save (g);
                const float cx = 17.0f, cy = 38.0f + nameHeight() * 0.5f;
                g.addTransform (juce::AffineTransform::rotation (-juce::MathConstants<float>::halfPi, cx, cy));
                g.setFont (uiFont (12.0f));
                g.drawText (index == 0 ? juce::String ("MASTER") : ins().name, juce::Rectangle<float> (cx - nameHeight() * 0.5f, cy - 10, (float) nameHeight(), 20), juce::Justification::centredLeft);
            }
            const auto area = meterArea().toFloat();
            for (int ch = 0; ch < 2; ++ch)
            {
                const float db = juce::Decibels::gainToDecibels (ins().peak[ch], -60.0f);
                const auto bar = area.withWidth (6.0f).translated (ch * 8.0f, 0);
                g.setColour (col::dark); g.fillRect (bar);
                g.setColour (col::line); g.drawRect (bar, 1.0f);
                juce::ColourGradient meter (juce::Colour (0xffff4f8a), 0, bar.getY(), col::accent, 0, bar.getBottom(), false);
                meter.addColour (0.2, col::accent2);
                g.setGradientFill (meter); g.fillRect (bar.withTop (bar.getBottom() - bar.getHeight() * juce::jlimit (0.0f, 1.0f, (db + 60) / 60)));
            }
            g.setColour (sel ? col::accent2 : col::line.withAlpha (0.7f)); g.drawRect (card, sel ? 1.5f : 1.0f);
            if (sel) col::glowStroke (g, col::chamfer (card.reduced (1), 3.0f), col::accent2, 1.0f);
        }
        void resized() override
        {
            const int top = 40 + nameHeight();
            mute.setBounds (getWidth() / 2 - 9, top, 18, 18);
            pan.setBounds (getWidth() / 2 - 15, top + 20, 30, 30);
            fader.setBounds (8, top + 54, getWidth() - 16, getHeight() - top - 54 - 28);
            solo.setBounds (getWidth() - 29, getHeight() - 24, 24, 20);
            arm.setBounds (6, getHeight() - 23, 18, 18);
        }
    };

    App& app;
    juce::Viewport view;
    juce::Component strips;
    juce::OwnedArray<Strip> items;
    juce::OwnedArray<juce::TextButton> slotButtons, bypass;
    juce::TextButton presets { "Vocal presets" }, inputButton, recModeButton;
    juce::Rectangle<int> curve;
    static constexpr int kSide = 224, kW = 54;

    Mixer (App& a) : app (a)
    {
        view.setViewedComponent (&strips, false);
        view.setScrollBarsShown (false, true);
        addAndMakeVisible (view); addAndMakeVisible (presets);
        presets.onClick = [this] { presetMenu(); };
        addAndMakeVisible (inputButton); addAndMakeVisible (recModeButton);
        inputButton.setTooltip ("Input for this track");
        recModeButton.setTooltip ("What gets recorded, and when you hear the input");
        inputButton.onClick = [this] { inputMenu(); };
        recModeButton.onClick = [this] { recordMenu(); };
        for (int s = 0; s < kSlots; ++s)
        {
            auto* b = slotButtons.add (new juce::TextButton());
            auto* y = bypass.add (new juce::TextButton());
            y->setComponentID ("led");
            y->setClickingTogglesState (true);
            y->setTooltip ("Effect on/off");
            b->onClick = [this, s] { auto& p = slot (s); if (p.id.isEmpty()) choose (s); else app.openEditor (p); };
            b->addMouseListener (this, false);
            y->onClick = [this, s, y] { slot (s).bypass = ! y->getToggleState(); };
            addAndMakeVisible (b); addAndMakeVisible (y);
        }
    }
    int insert()
    {
        app.selectedInsert = juce::jlimit (0, (int) app.engine.project.inserts.size() - 1, app.selectedInsert);
        return app.selectedInsert;
    }
    Plug& slot (int s) { return app.engine.project.inserts[(size_t) insert()]->slots[s]; }
    static const char* recModeName (int mode)
    {
        static const char* names[] = { "External input only", "External and mixer input", "Post effects", "Post EQ", "Post level and panning", "Post track" };
        return names[juce::jlimit (0, 5, mode)];
    }
    juce::PopupMenu buildInputMenu (int target)
    {
        juce::PopupMenu m;
        auto& in = *app.engine.project.inserts[(size_t) target];
        const auto names = app.inputNames();
        const auto dev = app.deviceName();
        auto* a = &app;
        auto add = [&] (const juce::String& text, int l, int r) { m.addItem (text, true, in.inL == l && in.inR == r, [a, target, l, r] { a->setInput (target, l, r); }); };
        if (names.isEmpty()) m.addItem ("No inputs found (check Options > Audio interface)", false, false, [] {});
        if (names.size() > 1)
        {
            m.addSectionHeader (dev + " - stereo");
            for (int i = 0; i + 1 < names.size(); i += 2) add (names[i] + " - " + names[i + 1], i, i + 1);
        }
        if (! names.isEmpty())
        {
            m.addSectionHeader (dev + " - mono");
            for (int i = 0; i < names.size(); ++i) add (names[i], i, -1);
        }
        m.addSeparator();
        add ("(none)", -1, -1);
        return m;
    }
    juce::PopupMenu buildRecordMenu (int target)
    {
        juce::PopupMenu m;
        auto& in = *app.engine.project.inserts[(size_t) target];
        auto* a = &app;
        auto set = [a, target] (bool monitor, int value)
        {
            { const juce::ScopedLock sl (a->engine.lock); auto& t = *a->engine.project.inserts[(size_t) target]; (monitor ? t.monitorMode : t.recMode) = value; }
            a->refresh();
        };
        m.addSectionHeader ("Record");
        for (int i = 0; i <= recPostTrack; ++i) m.addItem (recModeName (i), true, in.recMode == i, [set, i] { set (false, i); });
        m.addSectionHeader ("Monitor external input");
        const char* monitors[] = { "Off", "When armed", "On" };
        for (int i = 0; i <= monOn; ++i) m.addItem (monitors[i], true, in.monitorMode == i, [set, i] { set (true, i); });
        return m;
    }
    void inputMenu()  { buildInputMenu (insert()).showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&inputButton)); }
    void recordMenu() { buildRecordMenu (insert()).showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&recModeButton)); }
    void presetMenu()
    {
        const int target = insert();
        juce::PopupMenu m;
        m.addSectionHeader ("Apply to " + app.engine.project.inserts[(size_t) target]->name + " (replaces its effects)");
        for (auto& n : App::factoryPresets()) m.addItem (n, [this, n, target] { app.applyFactoryPreset (n, target); });
        auto mine = app.presetFolder().findChildFiles (juce::File::findFiles, false, "*.cuchain");
        mine.sort();
        if (! mine.isEmpty()) m.addSectionHeader ("My presets");
        for (auto& f : mine) m.addItem (f.getFileNameWithoutExtension(), [this, f, target] { app.loadChainPreset (f, target); });
        m.addSeparator();
        m.addItem ("Save these effects as a preset...", [this, target] { savePreset (target); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presets));
    }
    void savePreset (int target)
    {
        auto* w = new juce::AlertWindow ("Save preset", "Name your vocal preset", juce::MessageBoxIconType::NoIcon);
        w->addTextEditor ("n", "My vocal");
        w->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
        w->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
        auto* a = &app;
        w->enterModalState (true, juce::ModalCallbackFunction::create ([a, w, target] (int r)
        {
            if (r == 1 && target < (int) a->engine.project.inserts.size()) a->saveChainPreset (target, w->getTextEditorContents ("n"));
        }), true);
    }
    void choose (int s)
    {
        const int target = insert();
        juce::PopupMenu m;
        app.addPluginItems (m, false, [this, s, target] (const juce::String& id, const juce::String& label) { app.addPlugin (id, label, false, target, s); });
        if (slot (s).id.isNotEmpty()) { m.addSeparator(); m.addItem ("Remove", [this, s] { app.replace (slot (s), Plug()); }); }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (slotButtons[s]));
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) for (int s = 0; s < kSlots; ++s) if (e.eventComponent == slotButtons[s]) choose (s);
        if (e.eventComponent == this && curve.contains (e.getPosition())) openEq();
    }
    Plug& trackEq() { return app.engine.project.inserts[(size_t) insert()]->eq; }
    CuEQ* eq() { return dynamic_cast<CuEQ*> (trackEq().proc.get()); }
    void openEq()
    {
        if (trackEq().id.isEmpty()) { app.replace (trackEq(), app.engine.createPlug ("cu:cuEQ")); repaint(); }
        app.openEditor (trackEq());
    }
    // ---- drop an effect onto a slot or a track
    bool isInterestedInDragSource (const SourceDetails& d) override { return d.description.toString().startsWith ("fx:"); }
    void itemDropped (const SourceDetails& d) override
    {
        const auto t = d.description.toString();
        int target = insert(), into = -1;
        for (int s = 0; s < kSlots; ++s) if (slotButtons[s]->getBounds().contains (d.localPosition)) into = s;
        for (auto* i : items) if (i->getScreenBounds().contains (localPointToGlobal (d.localPosition))) target = i->index;
        app.addPlugin (t.substring (3).upToFirstOccurrenceOf ("|", false, false), t.fromFirstOccurrenceOf ("|", false, false), false, target, into);
    }
    void paint (juce::Graphics& g) override
    {
        g.setColour (col::text); g.setFont (uiFont (12.5f, true));
        g.drawText (app.engine.project.inserts[(size_t) insert()]->name, getWidth() - kSide + 8, 0, kSide - 12, 18, juce::Justification::centredLeft);
        if (curve.isEmpty()) return;
        const auto r = curve.toFloat();
        g.setColour (col::dark); g.fillRect (r);
        g.setColour (col::line.withAlpha (0.6f));
        for (int i = 1; i < 6; ++i) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * i / 6), r.getY(), r.getBottom());
        g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
        auto* q = eq();
        juce::Path p;
        for (int x = 0; x <= (int) r.getWidth(); x += 3)
        {
            const float db = q != nullptr ? juce::jlimit (-18.0f, 18.0f, q->responseDb (20.0 * std::pow (1000.0, x / r.getWidth()))) : 0.0f;
            const float y = r.getCentreY() - db * r.getHeight() / 40.0f;
            if (x == 0) p.startNewSubPath (r.getX(), y); else p.lineTo (r.getX() + x, y);
        }
        col::glowStroke (g, p, col::accent2, 1.6f);
        g.setColour (col::accent.withAlpha (0.8f)); g.drawRect (r, 1.0f);
        g.setColour (col::dim); g.setFont (uiFont (11.0f));
        g.drawText (q != nullptr ? "Track EQ (click to edit)" : "Track EQ (click to switch on)", curve.reduced (5, 3), juce::Justification::topLeft);
    }
    void updateSlots()
    {
        for (int s = 0; s < kSlots; ++s)
        {
            auto& p = slot (s);
            slotButtons[s]->setButtonText (p.id.isEmpty() ? "Slot " + juce::String (s + 1) : p.proc == nullptr ? p.label + " (missing)" : p.label);
            slotButtons[s]->setColour (juce::TextButton::textColourOffId, p.id.isEmpty() ? col::dim : col::text);
            bypass[s]->setToggleState (p.id.isNotEmpty() && ! p.bypass, juce::dontSendNotification);
        }
        auto& in = *app.engine.project.inserts[(size_t) insert()];
        const auto names = app.inputNames();
        juce::String chosen = "(none)";
        if (in.inL >= 0) chosen = in.inL < names.size() ? names[in.inL] + (in.inR >= 0 && in.inR < names.size() ? " - " + names[in.inR] : juce::String()) : juce::String ("Input not connected");
        inputButton.setButtonText ("IN: " + chosen);
        recModeButton.setButtonText (juce::String ("REC: ") + recModeName (in.recMode));
        for (auto* i : items) i->repaint();
        repaint();
    }
    void rebuild()
    {
        items.clear();
        for (int i = 0; i < (int) app.engine.project.inserts.size(); ++i)
        {
            auto* strip = items.add (new Strip (app, i));
            strip->selected = [this] { updateSlots(); };
            strips.addAndMakeVisible (strip);
        }
        resized();
        updateSlots();
    }
    void resized() override
    {
        view.setBounds (0, 0, getWidth() - kSide, getHeight());
        strips.setSize (items.size() * kW, view.getHeight() - view.getScrollBarThickness());
        for (int i = 0; i < items.size(); ++i) items[i]->setBounds (i * kW, 0, kW, strips.getHeight());
        const int x = getWidth() - kSide + 6, w = kSide - 8;
        presets.setBounds (x, 20, w, 24);
        const int curveH = getHeight() > 300 ? juce::jmin (90, getHeight() / 5) : 0;
        const int h = juce::jlimit (14, 28, (getHeight() - 50 - curveH - 60) / kSlots);
        inputButton.setBounds (x, getHeight() - 52, w, 24);
        recModeButton.setBounds (x, getHeight() - 26, w, 24);
        for (int s = 0; s < kSlots; ++s)
        {
            slotButtons[s]->setBounds (x, 48 + s * h, w - 22, h - 2);
            bypass[s]->setBounds (x + w - 18, 48 + s * h + (h - 16) / 2, 16, 16);
        }
        curve = curveH > 0 ? juce::Rectangle<int> (x, 52 + kSlots * h, w, juce::jmax (0, getHeight() - 108 - kSlots * h)) : juce::Rectangle<int>();
    }
};

//============================================================================== browser (plugins, drum kits)
struct Browser : juce::Component, juce::ListBoxModel
{
    enum Kind { group, plugin, folder, sound, action };
    struct Row { Kind kind; int depth; juce::String text, id; juce::File file; bool instrument = false; };
    App& app;
    juce::ListBox list;
    juce::TextEditor search;
    juce::TextButton all { "All" }, plugins { "Plugins" }, sounds { "Sounds" };
    juce::TextButton addKitButton { "+ Drum kit folder" }, addPluginButton { "+ Plugin folder" };
    std::function<void()> addPluginFolder = [] {};
    std::vector<Row> rows;
    juce::Array<juce::File> kits;
    juce::StringArray open;
    int tab = 0;
    juce::File info;           // what the panel at the bottom describes
    juce::Image cover;
    std::unique_ptr<juce::FileChooser> chooser;

    Browser (App& a) : app (a)
    {
        list.setModel (this); list.setRowHeight (23);
        list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        juce::StringArray saved;
        saved.addLines (store().loadFileAsString());
        for (auto& p : saved) if (juce::File::isAbsolutePath (p)) kits.addIfNotAlreadyThere (juce::File (p));
        open.add ("g:Plugin database"); open.add ("g:Instruments");
        for (auto* c : std::initializer_list<juce::Component*> { &list, &search, &all, &plugins, &sounds, &addKitButton, &addPluginButton }) addAndMakeVisible (c);
        search.setTextToShowWhenEmpty ("Search", col::dim);
        search.setColour (juce::TextEditor::backgroundColourId, col::dark);
        search.setColour (juce::TextEditor::textColourId, col::text);
        search.setColour (juce::TextEditor::outlineColourId, col::line);
        search.setColour (juce::TextEditor::focusedOutlineColourId, col::accent2);
        search.setIndents (8, 6);
        search.onTextChange = [this] { update(); };
        all.onClick = [this] { showTab (0); };
        plugins.onClick = [this] { showTab (1); };
        sounds.onClick = [this] { showTab (2); };
        all.setToggleState (true, juce::dontSendNotification);
        addPluginButton.onClick = [this] { addPluginFolder(); };
        addKitButton.onClick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Choose a drum kit folder");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                  [this] (const juce::FileChooser& fc) { addKit (fc.getResult()); });
        };
    }
    juce::File store() const { return app.engine.host.dir.getChildFile ("kits.txt"); }
    static bool isSound (const juce::File& f) { return f.hasFileExtension ("wav;aif;aiff;flac;ogg;mp3"); }
    void save()
    {
        juce::StringArray s;
        for (auto& k : kits) s.add (k.getFullPathName());
        store().replaceWithText (s.joinIntoString ("\n"));
    }
    void addKit (const juce::File& dir)
    {
        if (! dir.isDirectory()) return;
        kits.addIfNotAlreadyThere (dir);
        open.addIfNotAlreadyThere (dir.getFullPathName());
        save(); describe (dir); update();
    }
    void describe (const juce::File& f)
    {
        info = f;
        cover = {};
        const auto dir = f.isDirectory() ? f : f.getParentDirectory();
        for (auto& img : dir.findChildFiles (juce::File::findFiles, false, "*.png;*.jpg;*.jpeg"))
            if (img.getSize() < 8 * 1024 * 1024) { cover = juce::ImageFileFormat::loadFrom (img); if (cover.isValid()) break; }
        resized(); repaint();
    }
    void showTab (int t)
    {
        tab = t;
        all.setToggleState (t == 0, juce::dontSendNotification);
        plugins.setToggleState (t == 1, juce::dontSendNotification);
        sounds.setToggleState (t == 2, juce::dontSendNotification);
        update();
    }
    static juce::Array<juce::File> children (const juce::File& dir, bool folders)
    {
        auto found = dir.findChildFiles (folders ? juce::File::findDirectories : juce::File::findFiles, false);
        if (! folders) for (int i = found.size(); --i >= 0;) if (! isSound (found[i])) found.remove (i);
        found.sort();
        return found;
    }
    void addFolder (const juce::File& dir, int depth)
    {
        rows.push_back ({ folder, depth, dir.getFileName(), dir.getFullPathName(), dir });
        if (! open.contains (dir.getFullPathName()) || depth > 8 || rows.size() > 3000) return;
        for (auto& f : children (dir, true)) addFolder (f, depth + 1);
        for (auto& f : children (dir, false)) rows.push_back ({ sound, depth + 1, f.getFileNameWithoutExtension(), {}, f });
    }
    bool heading (const juce::String& name, int depth)
    {
        rows.push_back ({ group, depth, name, "g:" + name, {} });
        return open.contains ("g:" + name);
    }
    void addPlugins (bool instrument, int depth, const juce::String& query)
    {
        auto add = [&] (const juce::String& text, const juce::String& id)
        {
            if (query.isEmpty() || text.containsIgnoreCase (query)) rows.push_back ({ plugin, depth, text, id, {}, instrument });
        };
        for (auto& n : instrument ? cuInstrumentNames() : cuEffectNames()) add (n, "cu:" + n);
        for (auto& d : app.engine.host.list.getTypes()) if (d.isInstrument == instrument) add (d.name, "vst3:" + d.createIdentifierString());
    }
    void update()
    {
        rows.clear();
        const auto q = search.getText().trim();
        if (q.isNotEmpty())
        {
            if (tab != 2) { addPlugins (true, 0, q); addPlugins (false, 0, q); }
            if (tab != 1)
                for (auto& k : kits)
                    for (const auto& e : juce::RangedDirectoryIterator (k, true, "*", juce::File::findFiles))
                    {
                        if (rows.size() >= 300) break;
                        const auto f = e.getFile();
                        if (isSound (f) && f.getFileName().containsIgnoreCase (q)) rows.push_back ({ sound, 0, f.getFileNameWithoutExtension(), {}, f });
                    }
        }
        else
        {
            if (tab != 2 && heading ("Plugin database", 0))
            {
                if (heading ("Instruments", 1)) addPlugins (true, 2, q);
                if (heading ("Effects", 1)) addPlugins (false, 2, q);
            }
            if (tab != 1) for (auto& k : kits) addFolder (k, 0);
        }
        list.updateContent(); list.repaint(); repaint();
    }
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool sel) override
    {
        if (i >= (int) rows.size()) return;
        const auto& r = rows[(size_t) i];
        if (sel) { g.setColour (col::accent.withAlpha (0.28f)); g.fillRect (2, 0, w - 4, h); }
        g.setColour (col::line.withAlpha (0.35f)); g.drawHorizontalLine (h - 1, 8.0f, w - 4.0f);
        const float x = 10.0f + r.depth * 12.0f, cy = h * 0.5f;
        g.setColour (col::accent2);
        if (r.kind == folder || r.kind == group)
        {
            juce::Path p;    // a folder shape, filled when open
            p.startNewSubPath (x, cy - 5); p.lineTo (x + 4, cy - 5); p.lineTo (x + 6, cy - 3); p.lineTo (x + 12, cy - 3);
            p.lineTo (x + 12, cy + 5); p.lineTo (x, cy + 5); p.closeSubPath();
            if (open.contains (r.id)) g.fillPath (p); else g.strokePath (p, juce::PathStrokeType (1.3f));
        }
        else if (r.kind == plugin)
        {
            if (r.instrument) for (int k = 0; k < 3; ++k) g.fillRect (x + k * 4.0f, cy - 5, 3.0f, 10.0f);
            else { g.drawEllipse (x + 1, cy - 5, 10, 10, 1.3f); g.fillEllipse (x + 4, cy - 2, 4, 4); }
        }
        else for (int k = 0; k < 6; ++k) { const float a = (k % 3 == 1) ? 6.0f : (k % 2 == 0 ? 2.5f : 4.0f); g.fillRect (x + k * 2.2f, cy - a, 1.3f, a * 2); }
        g.setColour (r.kind == sound || r.kind == plugin ? col::text : col::text.brighter());
        g.setFont (uiFont (13.0f, r.kind == folder || r.kind == group));
        g.drawText (r.text, (int) x + 19, 0, w - (int) x - 22, h, juce::Justification::centredLeft);
    }
    juce::var getDragSourceDescription (const juce::SparseSet<int>& selected) override
    {
        const int i = selected.isEmpty() ? -1 : selected[0];
        if (i < 0 || i >= (int) rows.size()) return {};
        const auto& r = rows[(size_t) i];
        if (r.kind == sound) return "file:" + r.file.getFullPathName();
        if (r.kind == plugin) return juce::String (r.instrument ? "inst:" : "fx:") + r.id + "|" + r.text;
        return {};
    }
    void listBoxItemClicked (int i, const juce::MouseEvent& e) override
    {
        if (i >= (int) rows.size()) return;
        const auto r = rows[(size_t) i];
        if (e.mods.isPopupMenu()) { menu (r); return; }
        if (r.kind == sound) { app.engine.audition (r.file); describe (r.file); return; }
        if (r.kind != folder && r.kind != group) return;
        if (open.contains (r.id)) open.removeString (r.id); else open.add (r.id);
        if (r.kind == folder) describe (r.file);
        update();
    }
    void listBoxItemDoubleClicked (int i, const juce::MouseEvent&) override
    {
        if (i >= (int) rows.size()) return;
        const auto r = rows[(size_t) i];
        if (r.kind == sound) app.addSoundChannel (r.file);
        if (r.kind == plugin) app.addPlugin (r.id, r.text, r.instrument);
    }
    void menu (const Row& r)
    {
        juce::PopupMenu m;
        const auto f = r.file;
        if (r.kind == folder)
        {
            m.addItem ("Add all sounds in this folder to the channel rack", [this, f]
            {
                auto found = children (f, false);
                for (int i = 0; i < juce::jmin (32, found.size()); ++i) app.addSoundChannel (found[i]);
            });
            if (kits.contains (f)) m.addItem ("Remove this kit from the list", [this, f] { kits.removeFirstMatchingValue (f); save(); update(); });
        }
        if (r.kind == sound)
        {
            m.addItem ("Add as new channel", [this, f] { app.addSoundChannel (f); });
            m.addItem ("Load into selected channel", [this, f] { app.loadSound (f, app.selectedChannel); });
        }
        if (m.getNumItems() > 0) m.showMenuAsync (juce::PopupMenu::Options());
    }
    int infoHeight() const
    {
        if (info == juce::File()) return 0;
        return 52 + (cover.isValid() ? juce::jmin (getWidth() - 24, getHeight() / 4) : 0);
    }
    void paint (juce::Graphics& g) override
    {
        col::frame (g, getLocalBounds().toFloat(), 14.0f);
        const int h = infoHeight();
        if (h == 0) return;
        auto box = juce::Rectangle<int> (10, getHeight() - 44 - h, getWidth() - 20, h - 4);
        g.setColour (col::dark); g.fillRect (box);
        g.setColour (col::line); g.drawRect (box);
        box.reduce (6, 3);
        g.setColour (col::text); g.setFont (uiFont (12.0f, true)); g.drawText (info.getFileName(), box.removeFromTop (16), juce::Justification::centredLeft);
        g.setColour (col::dim); g.setFont (uiFont (11.0f)); g.drawText (info.getLastModificationTime().formatted ("%d/%m/%Y %H:%M"), box.removeFromTop (14), juce::Justification::centredLeft);
        g.drawText (info.getFullPathName(), box.removeFromTop (14), juce::Justification::centredLeft);
        if (cover.isValid()) g.drawImage (cover, box.toFloat(), juce::RectanglePlacement::centred);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (! kits.isEmpty() || tab != 2) return;
        g.setColour (col::dim); g.setFont (uiFont (12.5f));
        g.drawFittedText ("Add a drum kit folder below, or drag one onto the window. Unzip kits first.", list.getBounds().reduced (12), juce::Justification::centred, 5);
    }
    void resized() override
    {
        const int third = (getWidth() - 20) / 3;
        all.setBounds (10, 12, third, 25); plugins.setBounds (10 + third, 12, third, 25); sounds.setBounds (10 + third * 2, 12, third, 25);
        search.setBounds (10, 42, getWidth() - 20, 28);
        list.setBounds (8, 74, getWidth() - 16, juce::jmax (40, getHeight() - 74 - 44 - infoHeight()));
        const int half = (getWidth() - 22) / 2;
        addKitButton.setBounds (10, getHeight() - 38, half, 27); addPluginButton.setBounds (12 + half, getHeight() - 38, half, 27);
    }
};

//============================================================================== main window content
class MainComponent : public juce::Component, public juce::DragAndDropContainer, public juce::FileDragAndDropTarget, private juce::Timer
{
public:
    App app;
    juce::AudioDeviceManager device;
    ChannelRack rack { app };
    PianoRoll roll { app };
    Playlist playlist { app };
    Mixer mixer { app };
    Panel rackPanel { "Channel rack", rack }, rollPanel { "Piano roll", roll }, playlistPanel { "Playlist", playlist }, mixerPanel { "Mixer", mixer };

    MainComponent()
    {
        setLookAndFeel (&look);
        juce::LookAndFeel::setDefaultLookAndFeel (&look);
        for (auto* b : { &fileButton, &playButton, &stopButton, &recButton, &modeButton, &patButton, &addPat, &barsButton, &bPlaylist, &bRack, &bRoll, &bMixer, &optionsButton,
                         &editMenuButton, &addMenuButton, &patternsMenuButton, &viewMenuButton, &toolsMenuButton, &helpMenuButton })
            { addAndMakeVisible (b); b->setWantsKeyboardFocus (false); }
        for (auto* p : { &playlistPanel, &rackPanel, &rollPanel, &mixerPanel }) addAndMakeVisible (p);
        addAndMakeVisible (browser); addAndMakeVisible (tempo); addAndMakeVisible (swing); addAndMakeVisible (master);
        rollPanel.setVisible (false);

        tempo.setSliderStyle (juce::Slider::LinearBar);
        tempo.setRange (20, 400, 0.001); tempo.setTextValueSuffix (" BPM"); tempo.setSliderSnapsToMousePosition (false); tempo.setVelocityBasedMode (true);
        tempo.setColour (juce::Slider::trackColourId, juce::Colours::transparentBlack);
        tempo.onValueChange = [this] { app.engine.project.bpm = tempo.getValue(); };
        knob (swing, 0, 1, 0, "Swing"); swing.onValueChange = [this] { app.engine.project.swing = (float) swing.getValue(); };
        knob (master, 0, 1, 0.8, "Master volume"); master.onValueChange = [this] { app.engine.project.inserts[0]->vol = (float) master.getValue(); mixer.rebuild(); };

        playButton.onClick = [this] { togglePlay(); };
        stopButton.onClick = [this] { stopTransport(); };
        modeButton.onClick = [this] { stopTransport(); app.engine.songMode = ! app.engine.songMode; refresh(); };
        patButton.onClick = [this] { patternMenu(); };
        addPat.onClick = [this]
        {
            app.pushUndo();
            { const juce::ScopedLock sl (app.engine.lock);
              app.engine.project.patterns.push_back ({ "Pattern " + juce::String ((int) app.engine.project.patterns.size() + 1), 1, {} });
              app.engine.currentPattern = (int) app.engine.project.patterns.size() - 1; }
            refresh();
        };
        barsButton.onClick = [this]
        {
            juce::PopupMenu m;
            for (int b : { 1, 2, 4, 8, 16 }) m.addItem (juce::String (b) + (b == 1 ? " bar" : " bars"), [this, b] { app.engine.pattern().bars = b; refresh(); });
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&barsButton));
        };
        bPlaylist.onClick = [this] { toggle (playlistPanel); };
        bRack.onClick = [this] { toggle (rackPanel); };
        bRoll.onClick = [this] { toggle (rollPanel); };
        bMixer.onClick = [this] { toggle (mixerPanel); };
        optionsButton.onClick = [this] { optionsMenu(); };
        for (auto* b : { &fileButton, &editMenuButton, &addMenuButton, &patternsMenuButton, &viewMenuButton, &optionsButton, &toolsMenuButton, &helpMenuButton })
            b->setComponentID ("menu");
        editMenuButton.onClick = [this] { editMenu(); };
        addMenuButton.onClick = [this] { addMenu(); };
        patternsMenuButton.onClick = [this] { patternsMenu(); };
        viewMenuButton.onClick = [this] { viewMenu(); };
        toolsMenuButton.onClick = [this] { toolsMenu(); };
        helpMenuButton.onClick = [this] { helpMenu(); };
        modeButton.setComponentID ("mode");
        bPlaylist.setComponentID ("w_playlist"); bRack.setComponentID ("w_rack"); bRoll.setComponentID ("w_piano"); bMixer.setComponentID ("w_mixer");
        bPlaylist.setTooltip ("Playlist (F5)"); bRack.setTooltip ("Channel rack (F6)"); bRoll.setTooltip ("Piano roll (F7)"); bMixer.setTooltip ("Mixer (F9)");
        browser.addPluginFolder = [this] { choosePluginFolder(); };
        app.showMixer = [this] { mixerVisible = true; mixerPanel.show(); };
        recButton.onClick = [this] { toggleRecord(); };
        recButton.setComponentID ("rec");
        recButton.setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xffff4f6d));
        recButton.setTooltip ("Record from your interface (R)");
        fileButton.onClick = [this] { fileMenu(); };

        playButton.setComponentID ("play"); stopButton.setComponentID ("stop");
        playButton.setColour (juce::TextButton::buttonOnColourId, col::green);
        playButton.setTooltip ("Play / stop (Space)"); stopButton.setTooltip ("Stop");
        for (auto* p : { &playlistPanel, &rackPanel, &rollPanel, &mixerPanel }) p->onToggle = [this] { lightButtons(); };
        lightButtons();

        app.refresh = [self = this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<MainComponent> (self)] { if (safe != nullptr) safe->refresh(); }); };
        app.inputNames = [this] { auto* d = device.getCurrentAudioDevice(); return d != nullptr ? d->getInputChannelNames() : juce::StringArray(); };
        app.deviceName = [this] { auto* d = device.getCurrentAudioDevice(); return d != nullptr ? d->getName() : juce::String(); };
        app.enableInputs = [this] (int l, int r) { enableInputs (l, r); };
        app.showPianoRoll = [this] (int id) { app.selectedChannel = id; rollPanel.show(); roll.rebuild(); };

        app.engine.newDefaultProject();
        settings.load (app.engine.host.dir);
        app.engine.recordStereo = settings.recordStereo;
        app.engine.monitor = settings.monitor;
        startAudio();
        device.addAudioCallback (&app.engine);
        addMouseListener (this, true);
        setWantsKeyboardFocus (true);
        setSize (1280, 760);
        refresh();
        applyPerformance();
    }
    // Opens the saved interface. macOS asks for microphone access first.
    void startAudio()
    {
        juce::RuntimePermissions::request (juce::RuntimePermissions::recordAudio, [safe = juce::Component::SafePointer<MainComponent> (this)] (bool granted)
        {
            if (safe == nullptr) return;
            safe->device.initialise (granted ? 2 : 0, 2, safe->settings.audio.get(), true);
            safe->applyPerformance();    // the device may open after start-up on a Mac
        });
    }
    // Makes sure the interface is actually delivering the inputs the mixer asks for.
    void enableInputs (int left, int right)
    {
        auto* d = device.getCurrentAudioDevice();
        if (d == nullptr) return;
        const auto active = d->getActiveInputChannels();
        if ((left < 0 || active[left]) && (right < 0 || active[right])) return;
        auto setup = device.getAudioDeviceSetup();
        setup.inputChannels = active;
        setup.useDefaultInputChannels = false;
        if (left >= 0) setup.inputChannels.setBit (left);
        if (right >= 0) setup.inputChannels.setBit (right);
        const auto error = device.setAudioDeviceSetup (setup, true);
        if (error.isNotEmpty()) message ("Could not open that input", error);
    }
    void enableProjectInputs()
    {
        for (auto& i : app.engine.project.inserts) if (i->inL >= 0) enableInputs (i->inL, i->inR);
    }
    void rememberAudio()
    {
        if (auto x = device.createStateXml()) { settings.audio = std::move (x); settings.save(); }
    }
    ~MainComponent() override
    {
        app.engine.stopRecording();
        rememberAudio();
        device.removeAudioCallback (&app.engine);
        app.windows.clear();
        setLookAndFeel (nullptr);
        juce::LookAndFeel::setDefaultLookAndFeel (nullptr);
    }

    void lightButtons()
    {
        bPlaylist.setToggleState (playlistPanel.isVisible(), juce::dontSendNotification);
        bRack.setToggleState (rackPanel.isVisible(), juce::dontSendNotification);
        bRoll.setToggleState (rollPanel.isVisible(), juce::dontSendNotification);
        bMixer.setToggleState (mixerPanel.isVisible(), juce::dontSendNotification);
    }
    bool scanAtStartup() const { return settings.scanAtStartup; }
    // Low-end mode: a larger audio buffer (fewer crackles), fewer screen updates and no shadows.
    void applyPerformance()
    {
        startTimerHz (settings.lowSpec ? 15 : 30);
        col::glow = ! settings.lowSpec;
        auto setup = device.getAudioDeviceSetup();
        if (settings.lowSpec && setup.bufferSize > 0 && setup.bufferSize < 1024) { setup.bufferSize = 1024; device.setAudioDeviceSetup (setup, true); }
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override    // show edits made in one window in the others
    {
        for (auto* r : rack.rows) r->repaint();
        playlist.grid.repaint();
        playlist.picker.repaint();
    }
    void startScan (juce::StringArray only = {})
    {
        if (scanner != nullptr) return;
        scanner = std::make_unique<PluginScanner> (app.engine.host, std::move (only));
    }
    void stopScan()
    {
        scanner.reset();
        app.engine.host.save();
        status = "Scan stopped";
        browser.update();
        repaint();
    }
    void retrySkipped()
    {
        app.engine.host.list.clearBlacklistedFiles();
        app.engine.host.save();
        startScan();
    }
    void refresh()
    {
        auto& eng = app.engine;
        modeButton.setButtonText (eng.songMode ? "SONG" : "PAT");
        patButton.setButtonText (eng.pattern().name);
        barsButton.setButtonText (juce::String (eng.pattern().bars) + (eng.pattern().bars == 1 ? " bar" : " bars"));
        tempo.setValue (eng.project.bpm, juce::dontSendNotification);
        swing.setValue (eng.project.swing, juce::dontSendNotification);
        master.setValue (eng.project.inserts[0]->vol, juce::dontSendNotification);
        rack.rebuild(); roll.rebuild(); playlist.changed(); mixer.rebuild(); browser.update();
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        g.fillAll (col::bg);
        col::frame (g, { 2.0f, 2.0f, getWidth() - 4.0f, 92.0f }, 16.0f);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.setOpacity (1.0f);
        g.drawImage (juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize), juce::Rectangle<float> (14, 42, 44, 44));
        g.setColour (col::text); g.setFont (uiFont (15.0f, true)); g.drawText ("checkup", 63, 46, 76, 18, juce::Justification::centredLeft);
        g.setColour (col::accent2); g.setFont (uiFont (12.0f)); g.drawText ("studios", 63, 64, 76, 16, juce::Justification::centredLeft);

        for (auto box : { clock, info })
        {
            g.setColour (col::dark); g.fillPath (col::chamfer (box.toFloat(), 6.0f));
            col::glowStroke (g, col::chamfer (box.toFloat(), 6.0f), col::accent.withAlpha (0.7f), 1.0f);
        }
        const int t = (int) app.engine.position;
        const int cs = (int) (app.engine.position / kPPQ * 60.0 / app.engine.project.bpm * 100.0);
        g.setColour (col::text); g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 26.0f, juce::Font::bold));
        g.drawText (juce::String (cs / 6000) + ":" + juce::String (cs / 100 % 60).paddedLeft ('0', 2) + ":" + juce::String (cs % 100).paddedLeft ('0', 2), clock.withTrimmedRight (6).withTrimmedLeft (6), juce::Justification::centred);
        g.setColour (col::accent2); g.setFont (uiFont (12.0f, true));
        g.drawText ("BAR " + juce::String (t / kBar + 1) + " : " + juce::String (t % kBar / kStep + 1).paddedLeft ('0', 2), info.withHeight (19).translated (0, 3), juce::Justification::centred);
        g.setColour (col::dim); g.setFont (uiFont (11.5f));
        g.drawText ("CPU " + juce::String (cpu) + "%" + (settings.lowSpec ? "  low-end" : ""), info.withTrimmedTop (20), juce::Justification::centred);

        for (auto* p : { &playlistPanel, &rackPanel, &rollPanel, &mixerPanel })
            if (p->isVisible() && ! settings.lowSpec) juce::DropShadow (juce::Colours::black.withAlpha (0.6f), 18, { 0, 6 }).drawForRectangle (g, p->getBounds().reduced (8));
        g.setColour (col::dim); g.setFont (uiFont (10.0f, true));
        g.drawText ("VOL", master.getRight() + 1, master.getY(), 30, master.getHeight(), juce::Justification::centredLeft);
        g.drawText ("SWING", swing.getRight() + 1, swing.getY(), 44, swing.getHeight(), juce::Justification::centredLeft);
        if (status.isNotEmpty()) { g.setColour (col::dim); g.setFont (uiFont (12.0f)); g.drawText (status, 8, getHeight() - 19, getWidth() - 16, 18, juce::Justification::centredRight); }
    }
    void resized() override
    {
        // row 1: menus, transport, tempo, time
        int x = 14;
        auto menu = [&x] (juce::Component& c, int w) { c.setBounds (x, 13, w, 24); x += w; };
        menu (fileButton, 40); menu (editMenuButton, 42); menu (addMenuButton, 40); menu (patternsMenuButton, 76);
        menu (viewMenuButton, 46); menu (optionsButton, 68); menu (toolsMenuButton, 50); menu (helpMenuButton, 44);
        x += 14;
        auto put = [&x] (juce::Component& c, int y, int w, int h, int gap = 4) { c.setBounds (x, y, w, h); x += w + gap; };
        put (modeButton, 9, 50, 36, 8); put (playButton, 11, 36, 32); put (stopButton, 11, 36, 32); put (recButton, 11, 36, 32, 10);
        put (tempo, 11, 104, 32, 10);
        clock = { x, 9, 148, 36 }; x += 156;
        info = { x, 9, 118, 36 };
        // row 2: pattern and windows
        x = 148;
        put (patButton, 54, 150, 30); put (addPat, 54, 30, 30); put (barsButton, 54, 66, 30, 22);
        put (bPlaylist, 54, 38, 30); put (bRoll, 54, 38, 30); put (bRack, 54, 38, 30); put (bMixer, 54, 38, 30, 24);
        put (master, 51, 36, 36, 40); put (swing, 51, 36, 36);

        browser.setBounds (2, 96, 250, getHeight() - 116);
        const int left = 254, w = getWidth() - left - 2, h = getHeight() - 116;
        playlistPanel.setBounds (left, 96, w, h);
        rackPanel.setBounds (left + 24, 130, juce::jmin (740, w - 30), juce::jmin (320, h - 40));
        mixerPanel.setBounds (left + juce::jmax (0, w - 880), 96 + juce::jmax (0, h - 470), juce::jmin (880, w), juce::jmin (470, h));
        rollPanel.setBounds (left + 40, 120, juce::jmin (860, w - 50), juce::jmin (490, h - 30));
        mixerPanel.setVisible (mixerVisible);
    }

    bool keyPressed (const juce::KeyPress& k) override
    {
        if (k == juce::KeyPress::spaceKey) { togglePlay(); return true; }
        if (k == juce::KeyPress::F5Key) { toggle (playlistPanel); return true; }
        if (k == juce::KeyPress::F6Key) { toggle (rackPanel); return true; }
        if (k == juce::KeyPress::F7Key) { toggle (rollPanel); return true; }
        if (k == juce::KeyPress::F9Key) { toggle (mixerPanel); return true; }
        const auto c = juce::CharacterFunctions::toLowerCase ((juce::juce_wchar) k.getKeyCode());
        if (k.getModifiers().isCommandDown())
        {
            if (c == '1') { toggle (playlistPanel); return true; }
            if (c == '2') { toggle (rackPanel); return true; }
            if (c == '3') { toggle (rollPanel); return true; }
            if (c == '4') { toggle (mixerPanel); return true; }
            if (c == 's') { saveProject (false); return true; }
            if (c == 'o') { openDialog(); return true; }
            if (c == 'z') { app.doUndo(); return true; }
        }
        else if (c == 'l') { modeButton.triggerClick(); return true; }
        else if (c == 'r') { toggleRecord(); return true; }
        return false;
    }
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return juce::File (f[0]).isDirectory() || juce::File (f[0]).hasFileExtension ("flp;fst;cup;vst3;wav;aif;aiff;flac;ogg;mp3"); }
    void filesDropped (const juce::StringArray& files, int, int) override { open (juce::File (files[0])); }

    // One entry point for every kind of file the app understands.
    void open (const juce::File& f)
    {
        auto& eng = app.engine;
        juce::StringArray report;
        if (f.isDirectory() && ! f.hasFileExtension ("vst3")) { browser.showTab (2); browser.addKit (f); return; }
        if (f.hasFileExtension ("flp") || f.hasFileExtension ("cup"))
        {
            app.windows.clear(); app.undo.clear(); app.selectedInsert = 0;
            const bool isFl = f.hasFileExtension ("flp");
            if (isFl ? ! fl::importProject (eng, f, report) : ! eng.load (f)) { message ("Could not open", f.getFileName() + " is not a readable project."); return; }
            projectFile = isFl ? juce::File() : f;    // never overwrite an .flp
            enableProjectInputs();
            refresh();
            if (isFl) message ("Imported " + f.getFileName(), report.isEmpty() ? "Everything converted." : report.joinIntoString ("\n"));
        }
        else if (f.hasFileExtension ("fst")) loadPreset (f);
        else if (f.hasFileExtension ("vst3"))
        {
            eng.host.extraFolders.addIfNotAlreadyThere (f.getParentDirectory().getFullPathName());
            eng.host.list.removeFromBlacklist (f.getFullPathName());
            eng.host.save();
            if (scanner == nullptr) startScan ({ f.getFullPathName() });
        }
        else
        {
            auto plug = eng.createPlug ("cu:cuSampler");
            if (! static_cast<CuSampler*> (plug.proc.get())->loadFile (f)) { message ("Could not load", f.getFileName()); return; }
            app.selectedChannel = eng.addChannel (f.getFileNameWithoutExtension(), std::move (plug))->id;
            refresh();
        }
    }
    // An instrument preset becomes a new channel, an effect preset goes to the selected mixer insert.
    void loadPreset (const juce::File& f)
    {
        fl::FlPlugin fp;
        if (! fl::readPreset (f, fp)) { message ("Could not open", f.getFileName() + " is not a readable FL preset."); return; }
        juce::StringArray report;
        juce::PluginDescription d;
        const bool vst = fp.vstName.isNotEmpty() && app.engine.host.findByName (fp.vstName, d);
        const bool instrument = vst ? d.isInstrument : fl::equivalent (fp.display(), false).isEmpty();
        auto plug = fl::resolve (app.engine, fp, instrument, report);
        if (plug.id.isNotEmpty())
        {
            if (instrument) app.selectedChannel = app.engine.addChannel (f.getFileNameWithoutExtension(), std::move (plug))->id;
            else
            {
                auto& in = *app.engine.project.inserts[(size_t) app.selectedInsert];
                int s = 0;
                while (s < kSlots && in.slots[s].id.isNotEmpty()) ++s;
                if (s == kSlots) { message ("No free slot", "All effect slots on " + in.name + " are used."); return; }
                app.replace (in.slots[s], std::move (plug));
                report.add ("Added to " + in.name);
            }
        }
        refresh();
        message ("Preset: " + f.getFileNameWithoutExtension(), report.joinIntoString ("\n"));
    }

private:
    Look look;
    juce::TooltipWindow tooltips { this };
    juce::TextButton fileButton { "FILE" }, playButton { "Play" }, stopButton { "Stop" }, modeButton, patButton, addPat { "+" }, barsButton,
                     bPlaylist, bRack, bRoll, bMixer, optionsButton { "OPTIONS" }, recButton,
                     editMenuButton { "EDIT" }, addMenuButton { "ADD" }, patternsMenuButton { "PATTERNS" }, viewMenuButton { "VIEW" },
                     toolsMenuButton { "TOOLS" }, helpMenuButton { "HELP" };
    juce::Slider tempo, swing, master;
    juce::Rectangle<int> clock;
    Settings settings;
    int cpu = 0, lastStep = -1;
    juce::Rectangle<int> info;
    juce::Rectangle<int> cpuArea() const { return info; }
    juce::String status;
    juce::File projectFile;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<PluginScanner> scanner;
    bool mixerVisible = false, wasPlaying = false;
    int ticks = 0;

    Browser browser { app };

    void toggle (Panel& p)
    {
        const bool show = ! p.isVisible();
        if (&p == &mixerPanel) mixerVisible = show;
        if (show) { p.show(); if (&p == &rollPanel) roll.rebuild(); } else p.setVisible (false);
    }
    juce::File recordingsFolder() const
    {
        return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Checkup Studios").getChildFile ("Recordings");
    }
    void stopTransport()
    {
        const bool was = app.engine.recording;
        app.engine.stop();
        refresh();
        if (was) { status = "Recording added to the playlist"; playlistPanel.show(); repaint(); }
    }
    void toggleRecord()
    {
        if (app.engine.recording) { stopTransport(); return; }
        enableProjectInputs();
        app.pushUndo();
        juce::String error;
        if (! app.engine.startRecording (recordingsFolder(), error)) { message ("Cannot record", error); return; }
        status = "Recording... press Stop or Space to finish";
        playlistPanel.show();
        refresh();
    }
    void togglePlay()
    {
        auto& e = app.engine;
        if (e.playing) stopTransport();
        else if (e.songMode && e.project.songLength() == 0) status = "Song mode is empty: click in the playlist to place a pattern";
        else { status.clear(); e.play(); }
        repaint();
    }
    void message (const juce::String& title, const juce::String& body)
    {
        juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, title, body);
    }
    void choose (const juce::String& title, const juce::String& pattern, bool saving, std::function<void (const juce::File&)> done)
    {
        chooser = std::make_unique<juce::FileChooser> (title, projectFile, pattern);
        const int flags = saving ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting : juce::FileBrowserComponent::openMode;
        chooser->launchAsync (flags | juce::FileBrowserComponent::canSelectFiles, [done] (const juce::FileChooser& fc) { if (fc.getResult() != juce::File()) done (fc.getResult()); });
    }
    void openDialog() { choose ("Open", "*.cup;*.flp;*.fst", false, [this] (const juce::File& f) { open (f); }); }
    void saveProject (bool saveAs)
    {
        auto write = [this] (const juce::File& f)
        {
            if (app.engine.save (f)) { projectFile = f; status = "Saved " + f.getFileName(); repaint(); }
            else message ("Save failed", f.getFullPathName());
        };
        if (! saveAs && projectFile != juce::File()) write (projectFile);
        else choose ("Save project", "*.cup", true, [write] (const juce::File& f) { write (f.withFileExtension ("cup")); });
    }
    void fileMenu()
    {
        juce::PopupMenu m;
        m.addItem ("New", [this] { app.windows.clear(); app.undo.clear(); app.selectedInsert = 0; projectFile = juce::File(); app.engine.newDefaultProject(); refresh(); });
        m.addItem ("Open project or FL file (.cup .flp .fst)...", [this] { openDialog(); });
        m.addItem ("Save", [this] { saveProject (false); });
        m.addItem ("Save as...", [this] { saveProject (true); });
        m.addItem ("Export WAV...", [this] { choose ("Export WAV", "*.wav", true, [this] (const juce::File& f)
        {
            const bool ok = app.engine.exportWav (f.withFileExtension ("wav"));
            message (ok ? "Exported" : "Export failed", ok ? f.withFileExtension ("wav").getFullPathName() : "Nothing to render, or the file could not be written.");
        }); });
        m.addSeparator();
        m.addItem ("Undo (notes and clips)", ! app.undo.empty(), false, [this] { app.doUndo(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&fileButton));
    }
    void choosePluginFolder()
    {
        chooser = std::make_unique<juce::FileChooser> ("Folder containing .vst3 plugins");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
        {
            if (! fc.getResult().isDirectory()) return;
            app.engine.host.extraFolders.addIfNotAlreadyThere (fc.getResult().getFullPathName());
            app.engine.host.save();
            startScan();
        });
    }
    void popup (juce::PopupMenu& m, juce::Component& under) { m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&under)); }
    void editMenu()
    {
        juce::PopupMenu m;
        m.addItem ("Undo (notes and clips)", ! app.undo.empty(), false, [this] { app.doUndo(); });
        popup (m, editMenuButton);
    }
    void addMenu()
    {
        juce::PopupMenu m, inst, fx;
        app.addPluginItems (inst, true, [this] (const juce::String& id, const juce::String& label) { app.addPlugin (id, label, true); rackPanel.show(); });
        app.addPluginItems (fx, false, [this] (const juce::String& id, const juce::String& label) { app.addPlugin (id, label, false); });
        m.addSubMenu ("Instrument channel", inst);
        m.addSubMenu ("Effect on selected mixer track", fx);
        m.addItem ("Sound file...", [this] { choose ("Add a sound", "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3", false, [this] (const juce::File& f) { app.addSoundChannel (f); }); });
        popup (m, addMenuButton);
    }
    void patternsMenu()
    {
        juce::PopupMenu m;
        m.addItem ("New pattern", [this] { addPat.triggerClick(); });
        m.addSeparator();
        auto& v = app.engine.project.patterns;
        for (int i = 0; i < (int) v.size(); ++i) m.addItem (v[(size_t) i].name, true, i == app.engine.currentPattern, [this, i] { app.engine.currentPattern = i; refresh(); });
        popup (m, patternsMenuButton);
    }
    void viewMenu()
    {
        juce::PopupMenu m;
        m.addItem ("Playlist    F5", true, playlistPanel.isVisible(), [this] { toggle (playlistPanel); });
        m.addItem ("Channel rack    F6", true, rackPanel.isVisible(), [this] { toggle (rackPanel); });
        m.addItem ("Piano roll    F7", true, rollPanel.isVisible(), [this] { toggle (rollPanel); });
        m.addItem ("Mixer    F9", true, mixerPanel.isVisible(), [this] { toggle (mixerPanel); });
        popup (m, viewMenuButton);
    }
    void toolsMenu()
    {
        juce::PopupMenu m;
        m.addItem ("Add drum kit folder...", [this] { browser.addKitButton.triggerClick(); });
        m.addItem ("Add plugin folder...", [this] { choosePluginFolder(); });
        if (scanner == nullptr) m.addItem ("Scan for VST3 plugins now", [this] { startScan(); });
        else m.addItem ("Stop scanning", [this] { stopScan(); });
        m.addItem ("Show recordings folder", [this] { recordingsFolder().createDirectory(); recordingsFolder().revealToUser(); });
        popup (m, toolsMenuButton);
    }
    void helpMenu()
    {
        juce::PopupMenu m;
        m.addItem ("Keyboard shortcuts", [this] { message ("Shortcuts", "Space  play / stop\nR  record\nL  pattern / song\nF5 F6 F7 F9  playlist, rack, piano roll, mixer\nCtrl (Cmd) + S / O / Z  save, open, undo"); });
        m.addItem ("About", [this] { message ("Checkup Studios", "Version 1.0\nBuilt with JUCE."); });
        popup (m, helpMenuButton);
    }
    void showAudioSettings()
    {
        // up to 32 inputs so every socket on an interface can be ticked
        auto* sel = new juce::AudioDeviceSelectorComponent (device, 0, 32, 2, 2, false, false, false, false);
        sel->setSize (520, 520);
        juce::DialogWindow::LaunchOptions o;
        o.content.setOwned (sel); o.dialogTitle = "Audio interface"; o.dialogBackgroundColour = col::panel;
        o.useNativeTitleBar = true;
        o.launchAsync();
    }
    void optionsMenu()
    {
        juce::PopupMenu m;
        m.addSectionHeader ("Audio");
        m.addItem ("Audio interface, inputs and outputs...", [this] { showAudioSettings(); });
        m.addItem ("Record in stereo", true, settings.recordStereo, [this] { app.engine.recordStereo = settings.recordStereo = ! settings.recordStereo; settings.save(); });
        m.addItem ("Hear my input when no mixer track has one", true, settings.monitor, [this] { app.engine.monitor = settings.monitor = ! settings.monitor; settings.save(); });
        m.addItem ("Show recordings folder", [this] { recordingsFolder().createDirectory(); recordingsFolder().revealToUser(); });
        m.addSectionHeader ("Performance");
        m.addItem ("Low-end PC mode", true, settings.lowSpec, [this]
        {
            settings.lowSpec = ! settings.lowSpec;
            col::glow = ! settings.lowSpec;
            repaint();
            settings.save();
            if (! settings.lowSpec)
            {
                auto setup = device.getAudioDeviceSetup();
                setup.bufferSize = 0;    // back to the device default
                device.setAudioDeviceSetup (setup, true);
            }
            applyPerformance();
        });
        m.addSectionHeader ("VST3 plugins");
        if (scanner == nullptr) m.addItem ("Scan for VST3 plugins now", [this] { startScan(); });
        else m.addItem ("Stop scanning", [this] { stopScan(); });
        if (scanner == nullptr && ! app.engine.host.list.getBlacklistedFiles().isEmpty())
            m.addItem ("Retry plugins that failed to scan", [this] { retrySkipped(); });
        m.addItem ("Scan automatically at startup", true, settings.scanAtStartup, [this] { settings.scanAtStartup = ! settings.scanAtStartup; settings.save(); });
        m.addItem ("Add a plugin folder...", [this] { choosePluginFolder(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&optionsButton));
    }
    void patternMenu()
    {
        juce::PopupMenu m;
        auto& v = app.engine.project.patterns;
        for (int i = 0; i < (int) v.size(); ++i) m.addItem (v[(size_t) i].name, true, i == app.engine.currentPattern, [this, i] { app.engine.currentPattern = i; refresh(); });
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&patButton));
    }
    void timerCallback() override
    {
        if (scanner != nullptr)
        {
            // the work is in another process; this only reports progress
            juce::String now;
            if (scanner->isThreadRunning())
                now = "Scanning plugins " + juce::String (scanner->done.load()) + "/" + juce::String (scanner->total.load()) + "  " + scanner->current();
            else
            {
                now = juce::String (app.engine.host.list.getNumTypes()) + " VST3 plugins available";
                if (scanner->skipped > 0) now << "  (" << scanner->skipped.load() << " skipped: would not load)";
                scanner.reset();
                app.engine.host.save();
                browser.update();
            }
            if (now != status) { status = now; repaint (0, getHeight() - 20, getWidth(), 20); }
        }
        const bool playing = app.engine.playing;
        playButton.setToggleState (playing, juce::dontSendNotification);
        recButton.setToggleState (app.engine.recording, juce::dontSendNotification);
        if (app.engine.recording && playlist.grid.xOf ((int) app.engine.position) > playlist.grid.getWidth() - 40)
            playlist.grid.setSize (playlist.grid.getWidth() + 600, playlist.grid.getHeight());
        if (playing || wasPlaying)
        {
            const int step = playing ? (int) (app.engine.position / kStep) : -1;
            if (step != lastStep)      // the rack and clock only change once per step
            {
                if (rackPanel.isVisible()) for (auto* r : rack.rows) r->repaint();
                repaint (clock); repaint (info);
                lastStep = step;
            }
            if (rollPanel.isVisible()) roll.grid.movePlayhead();
            if (playlistPanel.isVisible()) playlist.grid.movePlayhead();
        }
        wasPlaying = playing;
        if (mixerPanel.isVisible()) for (auto* s : mixer.items) s->updateMeter();
        if (++ticks % (settings.lowSpec ? 15 : 30) == 0)
        {
            const int now = juce::roundToInt (device.getCpuUsage() * 100.0);
            if (now != cpu) { cpu = now; repaint (cpuArea()); }
        }
    }
};
