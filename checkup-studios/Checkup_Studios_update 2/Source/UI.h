// Checkup Studios interface: toolbar, browser, channel rack, piano roll, playlist, mixer.
#pragma once
#include "FlImport.h"
#include <BinaryData.h>

namespace col
{
const juce::Colour bg (0xff0e1015), panel (0xff191c24), raised (0xff242834), dark (0xff12141b), line (0xff333948), text (0xffeef0f6),
                   dim (0xff8b92a6), accent (0xffff7a3d), accent2 (0xffff4f81), green (0xff4ee6a8), teal (0xff45c8ff);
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
        if (kind == "close") { if (over) { g.setColour (col::accent2.withAlpha (0.8f)); g.fillRoundedRectangle (r, radius); } return; }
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
        else if (kind != "led") LookAndFeel_V4::drawButtonText (g, b, over, down);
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
        col::block (g, cap, juce::Colour (0xffc9cfdd), 4);
        g.setColour (col::accent); g.fillRect (cap.reduced (3, 0).withSizeKeepingCentre (16, 2));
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
        const auto r = getLocalBounds().toFloat().reduced (0.5f);
        g.setColour (col::panel); g.fillRoundedRectangle (r, 12.0f);
        g.setGradientFill (col::vertical (col::raised, col::panel, r.withHeight ((float) kHeader)));
        juce::Path head; head.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), (float) kHeader, 12.0f, 12.0f, true, true, false, false); g.fillPath (head);
        g.setGradientFill ({ col::accent, 14.0f, 0, col::accent2, 14.0f, 24.0f, false }); g.fillRoundedRectangle (13.0f, 10.0f, 4.0f, 15.0f, 2.0f);
        g.setColour (col::text); g.setFont (uiFont (13.5f, true));
        g.drawText (title, 26, 0, getWidth() - 70, kHeader, juce::Justification::centredLeft);
        g.setColour (juce::Colours::white.withAlpha (0.09f)); g.drawRoundedRectangle (r, 12.0f, 1.0f);
    }
    void moved() override { if (auto* p = getParentComponent()) p->repaint(); }
    void visibilityChanged() override { if (auto* p = getParentComponent()) p->repaint(); if (onToggle) onToggle(); }
    std::function<void()> onToggle;
    void resized() override
    {
        close.setBounds (getWidth() - 32, 6, 22, 22);
        content.setBounds (getLocalBounds().withTrimmedTop (kHeader).reduced (6, 0).withTrimmedBottom (8));
        corner.setBounds (getWidth() - 14, getHeight() - 14, 14, 14);
        corner.toFront (false);
    }
    void mouseDown (const juce::MouseEvent& e) override { toFront (true); dragger.startDraggingComponent (this, e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (e.getMouseDownY() < kHeader) dragger.dragComponent (this, e, &limits); }
    void show() { setVisible (true); toFront (true); }
};

//============================================================================== channel rack
struct ChannelRack : juce::Component
{
    struct Row : juce::Component
    {
        App& app; int id;
        juce::TextButton led, name;
        juce::Slider pan, vol, route;
        static constexpr int kLeft = 270, kW = 24;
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
            name.getProperties().set ("tint", col::forIndex (c.id).toString());
            name.setTooltip ("Click: plugin window. Right-click: options");
            name.onClick = [this] { app.selectedChannel = id; if (auto* ch = get()) { app.engine.preview (id, 60); app.openEditor (ch->plug); } getParentComponent()->repaint(); };
            name.addMouseListener (this, false);
            for (auto* comp : { (juce::Component*) &led, (juce::Component*) &pan, (juce::Component*) &vol, (juce::Component*) &route, (juce::Component*) &name })
                addAndMakeVisible (comp);
        }
        Channel* get() { return app.engine.project.find (id); }
        void resized() override
        {
            led.setBounds (3, 7, 18, 18); pan.setBounds (24, 1, 30, 30); vol.setBounds (54, 1, 30, 30);
            route.setBounds (87, 4, 32, 24); name.setBounds (124, 2, 136, 28);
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
            if (app.selectedChannel == id) { g.setColour (juce::Colours::white.withAlpha (0.045f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 7.0f); }
            const auto& pt = app.engine.pattern();
            const int now = app.engine.playing && ! app.engine.songMode ? (int) (app.engine.position / kStep) : -1;
            for (int s = 0; s < steps(); ++s)
            {
                const juce::Rectangle<float> r ((float) (kLeft + s * kW + (s / 4) * 3), 3.0f, kW - 4.0f, 26.0f);
                const bool on = lit (s);
                const auto tint = col::forIndex (id);
                if (on) { g.setColour (tint.withAlpha (0.22f)); g.fillRoundedRectangle (r.expanded (2.0f), 7.0f); col::block (g, r, tint, 5.0f); }
                else { g.setColour ((s / 4) % 2 == 0 ? col::raised.brighter (0.08f) : col::raised.darker (0.18f)); g.fillRoundedRectangle (r, 5.0f); }
                if (s == now) { g.setColour (col::text); g.drawRoundedRectangle (r, 5.0f, 1.8f); }
            }
            juce::ignoreUnused (pt);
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
        list.setSize (w, rows.size() * 34 + 4);
        for (int i = 0; i < rows.size(); ++i) rows[i]->setBounds (0, 2 + i * 34, w, 32);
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
    static constexpr int kHead = 92, kRuler = 22, kTrack = 34, kTracks = 32;
    struct Grid : juce::Component, juce::FileDragAndDropTarget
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
            for (int i = 0; i < kTracks; ++i) g.drawText ("Track " + juce::String (i + 1), left + 8, kRuler + i * kTrack, kHead - 8, kTrack, juce::Justification::centredLeft);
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
            if (e.x < p.view.getViewPositionX() + kHead) return;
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

    App& app;
    PianoRoll::View view;
    Grid grid { *this };
    float zoom = 0.16f;
    Playlist (App& a) : app (a) { view.setViewedComponent (&grid, false); addAndMakeVisible (view); }
    void changed()
    {
        const int end = juce::jmax (app.engine.project.songLength(), 32 * kBar) + 8 * kBar;
        grid.setSize (kHead + (int) (end * zoom), kRuler + kTracks * kTrack);
        grid.repaint();
    }
    void resized() override { view.setBounds (getLocalBounds()); changed(); }
    void mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) override
    {
        if (e.mods.isCommandDown()) { zoom = juce::jlimit (0.03f, 1.5f, zoom * (w.deltaY > 0 ? 1.15f : 0.87f)); changed(); }
    }
};

//============================================================================== mixer
struct Mixer : juce::Component
{
    struct Strip : juce::Component
    {
        App& app; int index;
        juce::Slider fader, pan;
        juce::TextButton mute { "M" }, solo { "S" };
        std::function<void()> selected;
        int drawn[2] = { -1, -1 };
        void updateMeter()
        {
            bool changed = false;
            for (int ch = 0; ch < 2; ++ch)
            {
                const int level = (int) (200.0f * juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (ins().peak[ch], -60.0f) + 60.0f) / 60.0f));
                changed = changed || level != drawn[ch];
                drawn[ch] = level;
            }
            if (changed) repaint (4, 60, 18, getHeight() - 90);
        }
        Strip (App& a, int i) : app (a), index (i)
        {
            auto& in = ins();
            fader.setSliderStyle (juce::Slider::LinearVertical);
            fader.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0);
            fader.setRange (0, 1); fader.setValue (in.vol, juce::dontSendNotification); fader.setDoubleClickReturnValue (true, 0.8);
            fader.setColour (juce::Slider::thumbColourId, col::accent);
            knob (pan, -1, 1, in.pan, "Pan");
            fader.onValueChange = [this] { ins().vol = (float) fader.getValue(); };
            pan.onValueChange = [this] { ins().pan = (float) pan.getValue(); };
            mute.setClickingTogglesState (true); solo.setClickingTogglesState (true);
            mute.setToggleState (in.mute, juce::dontSendNotification); solo.setToggleState (in.solo, juce::dontSendNotification);
            mute.onClick = [this] { ins().mute = mute.getToggleState(); };
            solo.onClick = [this] { ins().solo = solo.getToggleState(); };
            addAndMakeVisible (fader); addAndMakeVisible (pan); addAndMakeVisible (mute);
            if (i > 0) addAndMakeVisible (solo);
            fader.addMouseListener (this, false);
        }
        Insert& ins() { return *app.engine.project.inserts[(size_t) index]; }
        void mouseDown (const juce::MouseEvent&) override
        {
            app.selectedInsert = index;    // no rebuild here: the fader may be mid-drag
            if (selected) selected();
        }
        void paint (juce::Graphics& g) override
        {
            const bool sel = app.selectedInsert == index;
            const auto card = getLocalBounds().toFloat().reduced (2.0f);
            const auto tint = index == 0 ? col::accent : col::forIndex (index);
            g.setColour (sel ? col::raised.brighter (0.1f) : col::raised.withAlpha (0.55f)); g.fillRoundedRectangle (card, 8.0f);
            g.setColour (tint.withAlpha (sel ? 1.0f : 0.5f)); g.fillRoundedRectangle (card.withHeight (3.0f).reduced (10.0f, 0), 1.5f);
            if (sel) g.drawRoundedRectangle (card, 8.0f, 1.2f);
            g.setColour (col::text); g.setFont (uiFont (11.0f, true));
            g.drawFittedText (ins().name, 3, 6, getWidth() - 6, 28, juce::Justification::centred, 2);
            const int top = 66, h = getHeight() - top - 34;
            for (int ch = 0; ch < 2; ++ch)
            {
                const float db = juce::Decibels::gainToDecibels (ins().peak[ch], -60.0f);
                const float lvl = h * juce::jlimit (0.0f, 1.0f, (db + 60) / 60);
                const juce::Rectangle<float> bar (7.0f + ch * 7, (float) top, 5.0f, (float) h);
                g.setColour (col::dark); g.fillRoundedRectangle (bar, 2.5f);
                juce::ColourGradient meter (juce::Colour (0xffff4f6d), 0, bar.getY(), col::green, 0, bar.getBottom(), false);
                meter.addColour (0.25, juce::Colour (0xffffd25a));
                g.setGradientFill (meter); g.fillRoundedRectangle (bar.withTop (bar.getBottom() - lvl), 2.5f);
            }
        }
        void resized() override
        {
            pan.setBounds (getWidth() / 2 - 14, 34, 28, 28);
            fader.setBounds (22, 62, getWidth() - 24, getHeight() - 92);
            mute.setBounds (4, getHeight() - 26, 22, 20); solo.setBounds (30, getHeight() - 26, 22, 20);
        }
    };

    App& app;
    juce::Viewport view;
    juce::Component strips;
    juce::OwnedArray<Strip> items;
    juce::OwnedArray<juce::TextButton> slotButtons, bypass;
    static constexpr int kSide = 200, kW = 56;

    Mixer (App& a) : app (a)
    {
        view.setViewedComponent (&strips, false);
        view.setScrollBarsShown (false, true);
        addAndMakeVisible (view);
        for (int s = 0; s < kSlots; ++s)
        {
            auto* b = slotButtons.add (new juce::TextButton());
            auto* y = bypass.add (new juce::TextButton());
            y->setColour (juce::TextButton::buttonOnColourId, col::green);
            y->setClickingTogglesState (true);
            y->setComponentID ("led");
            y->setTooltip ("Effect on/off");
            b->onClick = [this, s] { auto& p = slot (s); if (p.id.isEmpty()) choose (s); else app.openEditor (p); };
            b->addMouseListener (this, false);
            y->onClick = [this, s, y] { slot (s).bypass = ! y->getToggleState(); };
            addAndMakeVisible (b); addAndMakeVisible (y);
        }
    }
    Plug& slot (int s)
    {
        app.selectedInsert = juce::jlimit (0, (int) app.engine.project.inserts.size() - 1, app.selectedInsert);
        return app.engine.project.inserts[(size_t) app.selectedInsert]->slots[s];
    }
    void choose (int s)
    {
        const int insert = app.selectedInsert;
        juce::PopupMenu m;
        app.addPluginItems (m, false, [this, s, insert] (const juce::String& id, const juce::String& label)
        {
            if (insert < (int) app.engine.project.inserts.size())
                app.replace (app.engine.project.inserts[(size_t) insert]->slots[s], app.engine.createPlug (id, label));
        });
        if (slot (s).id.isNotEmpty()) { m.addSeparator(); m.addItem ("Remove", [this, s] { app.replace (slot (s), Plug()); }); }
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (slotButtons[s]));
    }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) for (int s = 0; s < kSlots; ++s) if (e.eventComponent == slotButtons[s]) choose (s);
    }
    void updateSlots()
    {
        for (int s = 0; s < kSlots; ++s)
        {
            auto& p = slot (s);
            slotButtons[s]->setButtonText (p.id.isEmpty() ? "Slot " + juce::String (s + 1) : p.proc == nullptr ? p.label + " (missing)" : p.label);
            bypass[s]->setToggleState (p.id.isNotEmpty() && ! p.bypass, juce::dontSendNotification);
        }
        for (auto* i : items) i->repaint();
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
        for (int s = 0; s < kSlots; ++s)
        {
            const int h = juce::jmin (30, (getHeight() - 8) / kSlots);
            slotButtons[s]->setBounds (getWidth() - kSide + 6, 6 + s * h, kSide - 34, h - 4);
            bypass[s]->setBounds (getWidth() - 22, 6 + s * h + (h - 18) / 2, 14, 14);
        }
    }
};

//============================================================================== files tab (drum kits)
struct FilesView : juce::Component, juce::ListBoxModel
{
    struct Row { juce::File file; int depth; bool folder; };
    App& app;
    juce::TextButton add { "+ Add drum kit folder" };
    juce::ListBox list;
    std::vector<Row> rows;
    juce::Array<juce::File> kits;
    juce::StringArray open;       // expanded folders
    juce::String query;
    std::unique_ptr<juce::FileChooser> chooser;

    FilesView (App& a) : app (a)
    {
        list.setModel (this); list.setRowHeight (26);
        addAndMakeVisible (add); addAndMakeVisible (list);
        juce::StringArray saved;
        saved.addLines (store().loadFileAsString());
        for (auto& p : saved) if (juce::File::isAbsolutePath (p)) kits.addIfNotAlreadyThere (juce::File (p));
        add.onClick = [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Choose a drum kit folder");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories,
                                  [this] (const juce::FileChooser& fc) { addKit (fc.getResult()); });
        };
        update();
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
        save(); update();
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
        rows.push_back ({ dir, depth, true });
        if (! open.contains (dir.getFullPathName()) || depth > 8 || rows.size() > 3000) return;
        for (auto& f : children (dir, true)) addFolder (f, depth + 1);
        for (auto& f : children (dir, false)) rows.push_back ({ f, depth + 1, false });
    }
    void update()
    {
        rows.clear();
        if (query.isEmpty()) for (auto& k : kits) addFolder (k, 0);
        else
            for (auto& k : kits)
                for (const auto& e : juce::RangedDirectoryIterator (k, true, "*", juce::File::findFiles))
                {
                    if (rows.size() >= 300) break;
                    const auto f = e.getFile();
                    if (isSound (f) && f.getFileName().containsIgnoreCase (query)) rows.push_back ({ f, 0, false });
                }
        list.updateContent(); list.repaint(); repaint();
    }
    int getNumRows() override { return (int) rows.size(); }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool sel) override
    {
        if (i >= (int) rows.size()) return;
        const auto& r = rows[(size_t) i];
        if (sel) { g.setColour (col::raised); g.fillRoundedRectangle (6.0f, 1.0f, w - 12.0f, h - 2.0f, 7.0f); }
        const float x = 12.0f + r.depth * 11.0f;
        if (r.folder)
        {
            juce::Path p;
            if (open.contains (r.file.getFullPathName())) p.addTriangle (x, h * 0.4f, x + 9, h * 0.4f, x + 4.5f, h * 0.65f);
            else p.addTriangle (x + 2, h * 0.3f, x + 8, h * 0.5f, x + 2, h * 0.7f);
            g.setColour (col::accent); g.fillPath (p);
        }
        else { g.setColour (col::teal); g.fillEllipse (x + 1, h * 0.5f - 3, 6, 6); }
        g.setColour (col::text); g.setFont (uiFont (13.0f, r.folder));
        g.drawText (r.folder ? r.file.getFileName() : r.file.getFileNameWithoutExtension(), (int) x + 15, 0, w - (int) x - 19, h, juce::Justification::centredLeft);
    }
    void paintOverChildren (juce::Graphics& g) override
    {
        if (! rows.empty()) return;
        g.setColour (col::dim); g.setFont (uiFont (12.5f));
        g.drawFittedText (kits.isEmpty() ? "Add a folder of drum sounds, or drag one onto the window. Unzip kits first." : "Nothing found",
                          getLocalBounds().reduced (14).withTrimmedTop (40), juce::Justification::centredTop, 5);
    }
    void addChannel (const juce::File& f)
    {
        auto plug = app.engine.createPlug ("cu:cuSampler");
        if (! static_cast<CuSampler*> (plug.proc.get())->loadFile (f)) return;
        app.selectedChannel = app.engine.addChannel (f.getFileNameWithoutExtension(), std::move (plug))->id;
        app.refresh();
    }
    void loadIntoSelected (const juce::File& f)
    {
        if (auto* c = app.engine.project.find (app.selectedChannel))
            if (auto* s = dynamic_cast<CuSampler*> (c->plug.proc.get()))
            {
                if (s->loadFile (f)) { c->name = f.getFileNameWithoutExtension(); app.closeEditor (s); app.refresh(); }
                return;
            }
        addChannel (f);
    }
    void listBoxItemClicked (int i, const juce::MouseEvent& e) override
    {
        if (i >= (int) rows.size()) return;
        const auto r = rows[(size_t) i];
        if (e.mods.isPopupMenu()) { menu (r); return; }
        if (! r.folder) { app.engine.audition (r.file); return; }
        const auto path = r.file.getFullPathName();
        if (open.contains (path)) open.removeString (path); else open.add (path);
        update();
    }
    void listBoxItemDoubleClicked (int i, const juce::MouseEvent&) override
    {
        if (i < (int) rows.size() && ! rows[(size_t) i].folder) addChannel (rows[(size_t) i].file);
    }
    void menu (const Row& r)
    {
        juce::PopupMenu m;
        const auto f = r.file;
        if (r.folder)
        {
            m.addItem ("Add all sounds in this folder to the channel rack", [this, f]
            {
                auto sounds = children (f, false);
                for (int i = 0; i < juce::jmin (32, sounds.size()); ++i) addChannel (sounds[i]);
            });
            if (kits.contains (f)) m.addItem ("Remove this kit from the list", [this, f] { kits.removeFirstMatchingValue (f); save(); update(); });
        }
        else
        {
            m.addItem ("Add as new channel", [this, f] { addChannel (f); });
            m.addItem ("Load into selected channel", [this, f] { loadIntoSelected (f); });
        }
        m.showMenuAsync (juce::PopupMenu::Options());
    }
    void resized() override
    {
        add.setBounds (8, 4, getWidth() - 16, 28);
        list.setBounds (0, 38, getWidth(), getHeight() - 38);
    }
};

//============================================================================== main window content
class MainComponent : public juce::Component, public juce::FileDragAndDropTarget, private juce::Timer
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
        for (auto* b : { &fileButton, &playButton, &stopButton, &recButton, &modeButton, &patButton, &addPat, &barsButton, &bPlaylist, &bRack, &bRoll, &bMixer, &optionsButton })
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
        auto setup = device.getAudioDeviceSetup();
        if (settings.lowSpec && setup.bufferSize > 0 && setup.bufferSize < 1024) { setup.bufferSize = 1024; device.setAudioDeviceSetup (setup, true); }
        repaint();
    }
    void mouseUp (const juce::MouseEvent&) override    // show edits made in one window in the others
    {
        for (auto* r : rack.rows) r->repaint();
        playlist.grid.repaint();
    }
    void startScan()
    {
        if (scanner != nullptr) return;
        auto& h = app.engine.host;
        scanner = std::make_unique<juce::PluginDirectoryScanner> (h.list, h.format, h.searchPath(), true, h.dir.getChildFile ("crashed-plugins.txt"));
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
        const juce::Rectangle<float> bar (8, 8, getWidth() - 16.0f, 54);
        g.setGradientFill (col::vertical (col::raised.darker (0.15f), col::panel, bar)); g.fillRoundedRectangle (bar, 14.0f);
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawRoundedRectangle (bar, 14.0f, 1.0f);

        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.setOpacity (1.0f);
        g.drawImage (juce::ImageCache::getFromMemory (BinaryData::logo_png, BinaryData::logo_pngSize), juce::Rectangle<float> (13, 13, 44, 44));
        g.setColour (col::text); g.setFont (uiFont (15.0f, true)); g.drawText ("checkup", 61, 18, 70, 18, juce::Justification::centredLeft);
        g.setColour (col::dim); g.setFont (uiFont (12.0f)); g.drawText ("studios", 61, 34, 70, 16, juce::Justification::centredLeft);

        g.setColour (col::dark); g.fillRoundedRectangle (clock.toFloat(), 8.0f);
        g.setColour (col::green); g.setFont (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), 18.0f, juce::Font::bold));
        const int t = (int) app.engine.position;
        g.drawText (juce::String (t / kBar + 1) + ":" + juce::String (t % kBar / kStep + 1).paddedLeft ('0', 2), clock, juce::Justification::centred);

        g.setColour (col::dim); g.setFont (uiFont (12.0f));
        g.drawText ("Audio CPU " + juce::String (cpu) + "%" + (settings.lowSpec ? "  |  Low-end mode" : ""), cpuArea(), juce::Justification::centredLeft);
        for (auto* p : { &playlistPanel, &rackPanel, &rollPanel, &mixerPanel })
            if (p->isVisible() && ! settings.lowSpec) juce::DropShadow (juce::Colours::black.withAlpha (0.55f), 18, { 0, 6 }).drawForRectangle (g, p->getBounds().reduced (6));
        if (status.isNotEmpty()) { g.setColour (col::dim); g.setFont (uiFont (12.0f)); g.drawText (status, 8, getHeight() - 20, getWidth() - 16, 18, juce::Justification::centredRight); }
    }
    void resized() override
    {
        int x = 134;
        auto put = [&x] (juce::Component& c, int w, int gap = 4) { c.setBounds (x, 19, w, 32); x += w + gap; };
        put (fileButton, 46, 8); put (modeButton, 54); put (playButton, 40); put (stopButton, 40); put (recButton, 40, 8);
        put (tempo, 98); put (swing, 34, 6);
        clock = { x, 19, 70, 32 }; x += 78;
        put (patButton, 108); put (addPat, 30); put (barsButton, 58, 10);
        put (bPlaylist, 62, 2); put (bRack, 48, 2); put (bRoll, 50, 2); put (bMixer, 52, 8);
        put (master, 34); put (optionsButton, 68);
        browser.setBounds (8, 70, 190, getHeight() - 92);
        const int left = 206, w = getWidth() - left - 8, h = getHeight() - 92;
        rackPanel.setBounds (left, 70, juce::jmin (712, w), 250);
        playlistPanel.setBounds (left, 328, w, juce::jmax (170, h - 258));
        mixerPanel.setBounds (left + juce::jmax (0, w - 770), 70 + juce::jmax (0, h - 350), juce::jmin (770, w), juce::jmin (350, h));
        rollPanel.setBounds (left + 50, 100, juce::jmin (860, w - 60), juce::jmin (490, h - 40));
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
        if (f.isDirectory() && ! f.hasFileExtension ("vst3")) { browser.showFiles (true); files.addKit (f); return; }
        if (f.hasFileExtension ("flp") || f.hasFileExtension ("cup"))
        {
            app.windows.clear(); app.undo.clear(); app.selectedInsert = 0;
            const bool isFl = f.hasFileExtension ("flp");
            if (isFl ? ! fl::importProject (eng, f, report) : ! eng.load (f)) { message ("Could not open", f.getFileName() + " is not a readable project."); return; }
            projectFile = isFl ? juce::File() : f;    // never overwrite an .flp
            refresh();
            if (isFl) message ("Imported " + f.getFileName(), report.isEmpty() ? "Everything converted." : report.joinIntoString ("\n"));
        }
        else if (f.hasFileExtension ("fst")) loadPreset (f);
        else if (f.hasFileExtension ("vst3")) { eng.host.addFile (f); status = "Added " + f.getFileName(); refresh(); }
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
    juce::TextButton fileButton { "File" }, playButton { "Play" }, stopButton { "Stop" }, modeButton, patButton, addPat { "+" }, barsButton,
                     bPlaylist { "Playlist" }, bRack { "Rack" }, bRoll { "Piano" }, bMixer { "Mixer" }, optionsButton { "Options" }, recButton;
    juce::Slider tempo, swing, master;
    juce::Rectangle<int> clock;
    Settings settings;
    int cpu = 0, lastStep = -1;
    juce::Rectangle<int> cpuArea() const { return { 14, getHeight() - 20, 200, 18 }; }
    juce::String status;
    juce::File projectFile;
    std::unique_ptr<juce::FileChooser> chooser;
    std::unique_ptr<juce::PluginDirectoryScanner> scanner;
    bool mixerVisible = false, wasPlaying = false;
    int ticks = 0;

    struct Browser : juce::Component, juce::ListBoxModel
    {
        MainComponent& m;
        juce::ListBox list;
        struct Item { juce::String text, id, label; bool instrument; };
        std::vector<Item> items;
        juce::TextEditor search;
        juce::TextButton pluginsTab { "Plugins" }, filesTab { "Files" };
        bool showingFiles = false;
        void showFiles (bool files)
        {
            showingFiles = files;
            pluginsTab.setToggleState (! files, juce::dontSendNotification);
            filesTab.setToggleState (files, juce::dontSendNotification);
            list.setVisible (! files); m.files.setVisible (files);
            search.setTextToShowWhenEmpty (files ? "Search sounds" : "Search plugins", col::dim);
            search.repaint();
            if (files) { m.files.query = search.getText().trim(); m.files.update(); } else update();
        }
        Browser (MainComponent& o) : m (o)
        {
            list.setModel (this); list.setRowHeight (27); addAndMakeVisible (list); addAndMakeVisible (search);
            search.setTextToShowWhenEmpty ("Search plugins", col::dim);
            search.setColour (juce::TextEditor::backgroundColourId, col::dark);
            search.setColour (juce::TextEditor::textColourId, col::text);
            search.setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
            search.setColour (juce::TextEditor::focusedOutlineColourId, col::accent);
            search.setIndents (10, 7);
            search.onTextChange = [this] { m.files.query = search.getText().trim(); if (showingFiles) m.files.update(); else update(); };
            addAndMakeVisible (pluginsTab); addAndMakeVisible (filesTab); addChildComponent (m.files);
            pluginsTab.onClick = [this] { showFiles (false); };
            filesTab.onClick = [this] { showFiles (true); };
            pluginsTab.setToggleState (true, juce::dontSendNotification);
            search.onEscapeKey = [this] { search.clear(); update(); m.grabKeyboardFocus(); };
        }
        void update()
        {
            items.clear();
            items.push_back ({ "INSTRUMENTS", {}, {}, true });
            for (auto& n : cuInstrumentNames()) items.push_back ({ n, "cu:" + n, n, true });
            items.push_back ({ "EFFECTS", {}, {}, false });
            for (auto& n : cuEffectNames()) items.push_back ({ n, "cu:" + n, n, false });
            items.push_back ({ "VST3 PLUGINS", {}, {}, false });
            for (auto& d : m.app.engine.host.list.getTypes()) items.push_back ({ d.name, "vst3:" + d.createIdentifierString(), d.name, d.isInstrument });
            const auto q = search.getText().trim();
            if (q.isNotEmpty())
                items.erase (std::remove_if (items.begin(), items.end(), [&q] (const Item& i) { return i.id.isNotEmpty() && ! i.text.containsIgnoreCase (q); }), items.end());
            list.updateContent();
            list.repaint();
        }
        int getNumRows() override { return (int) items.size(); }
        void paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool sel) override
        {
            if (row >= (int) items.size()) return;
            const auto& it = items[(size_t) row];
            if (it.id.isEmpty())
            {
                g.setColour (col::dim); g.setFont (uiFont (11.0f, true));
                g.drawText (it.text, 14, 4, w - 18, h - 4, juce::Justification::centredLeft);
                return;
            }
            if (sel) { g.setColour (col::raised); g.fillRoundedRectangle (6.0f, 1.0f, w - 12.0f, h - 2.0f, 7.0f); }
            g.setColour (it.instrument ? col::accent : col::teal); g.fillEllipse (15.0f, h * 0.5f - 3.5f, 7.0f, 7.0f);
            g.setColour (col::text); g.setFont (uiFont (13.5f));
            g.drawText (it.text, 30, 0, w - 34, h, juce::Justification::centredLeft);
        }
        // Double-click: instruments become channels, effects go into the next free slot.
        void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override
        {
            const auto it = items[(size_t) row];
            if (it.id.isEmpty()) return;
            auto& app = m.app;
            if (it.instrument) app.selectedChannel = app.engine.addChannel (it.label, app.engine.createPlug (it.id, it.label))->id;
            else
            {
                auto& in = *app.engine.project.inserts[(size_t) app.selectedInsert];
                for (int s = 0; s < kSlots; ++s)
                    if (in.slots[s].id.isEmpty()) { app.replace (in.slots[s], app.engine.createPlug (it.id, it.label)); m.mixerVisible = true; m.mixerPanel.show(); break; }
            }
            app.refresh();
        }
        void paint (juce::Graphics& g) override { g.setColour (col::panel); g.fillRoundedRectangle (getLocalBounds().toFloat(), 12.0f); }
        void resized() override
        {
            const int half = (getWidth() - 20) / 2;
            pluginsTab.setBounds (8, 8, half, 28); filesTab.setBounds (12 + half, 8, half, 28);
            search.setBounds (8, 42, getWidth() - 16, 30);
            list.setBounds (0, 78, getWidth(), getHeight() - 84);
            m.files.setBounds (0, 78, getWidth(), getHeight() - 84);
        }
    };
    FilesView files { app };
    Browser browser { *this };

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
        m.addItem ("Hear my input (use headphones)", true, settings.monitor, [this] { app.engine.monitor = settings.monitor = ! settings.monitor; settings.save(); });
        m.addItem ("Show recordings folder", [this] { recordingsFolder().createDirectory(); recordingsFolder().revealToUser(); });
        m.addSectionHeader ("Performance");
        m.addItem ("Low-end PC mode", true, settings.lowSpec, [this]
        {
            settings.lowSpec = ! settings.lowSpec;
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
        else m.addItem ("Stop scanning", [this] { scanner.reset(); app.engine.host.save(); status = "Scan stopped"; browser.update(); repaint(); });
        m.addItem ("Scan automatically at startup", true, settings.scanAtStartup, [this] { settings.scanAtStartup = ! settings.scanAtStartup; settings.save(); });
        m.addItem ("Add a plugin folder...", [this]
        {
            chooser = std::make_unique<juce::FileChooser> ("Folder containing .vst3 plugins");
            chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectDirectories, [this] (const juce::FileChooser& fc)
            {
                if (! fc.getResult().isDirectory()) return;
                app.engine.host.extraFolders.addIfNotAlreadyThere (fc.getResult().getFullPathName());
                app.engine.host.save();
                startScan();
            });
        });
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
            // one plugin per tick on the message thread, so the window stays responsive
            juce::String name;
            status = "Scanning " + juce::File::createLegalFileName (scanner->getNextPluginFileThatWillBeScanned());
            if (! scanner->scanNextFile (true, name))
            {
                scanner.reset();
                app.engine.host.save();
                status = juce::String (app.engine.host.list.getNumTypes()) + " VST3 plugins available";
                browser.update();
            }
            repaint();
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
                repaint (clock);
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
