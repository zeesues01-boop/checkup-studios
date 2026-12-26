#include <JuceHeader.h>
#include "UI.h"
#include "SelfTest.h"

class CheckupApplication : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override    { return "Checkup Studios"; }
    const juce::String getApplicationVersion() override { return "1.0.0"; }

    struct Window : juce::DocumentWindow
    {
        Window() : DocumentWindow ("Checkup Studios", col::bg, allButtons)
        {
            setUsingNativeTitleBar (true);
            setContentOwned (new MainComponent(), true);
            setResizable (true, false);
            setResizeLimits (1180, 640, 8000, 5000);
            centreWithSize (getWidth(), getHeight());
            setVisible (true);
        }
        MainComponent& main() { return *static_cast<MainComponent*> (getContentComponent()); }
        void closeButtonPressed() override { juce::JUCEApplication::getInstance()->systemRequestedQuit(); }
    };

    void initialise (const juce::String&) override
    {
        const auto args = getCommandLineParameterArray();
        if (args.size() == 3 && args[0] == "--scan-plugin")    // started by PluginScanner
        {
#if JUCE_MAC
            juce::Process::setDockIconVisible (false);
#endif
            scanOnePlugin (args[1], juce::File (args[2]));
            std::_Exit (0);    // some plugins hang while being unloaded
        }
        if (args.contains ("--selftest"))
        {
            setApplicationReturnValue (runSelfTest (args));
            quit();
            return;
        }
        window = std::make_unique<Window>();
        auto& m = window->main();
        const int shot = args.indexOf ("--screenshot");
        if (shot >= 0) { takeScreenshot (args[shot + 1], args[shot + 2]); return; }
        if (m.scanAtStartup()) m.startScan();    // optional, off by default
        for (auto& a : args)
            if (juce::File::isAbsolutePath (a) && juce::File (a).existsAsFile()) m.open (juce::File (a));
    }
    void takeScreenshot (const juce::String& path, const juce::String& view)
    {
        auto& m = window->main();
        demoSong (m.app.engine);
        m.refresh();
        if (view == "mixer") { m.app.selectedInsert = 1; m.keyPressed (juce::KeyPress (juce::KeyPress::F9Key)); m.refresh(); }
        if (view == "rack" || view == "files") { m.app.selectedInsert = 1; }
        if (view == "mixer") m.app.applyFactoryPreset ("cu Vocal Space", 1);
        if (view == "main") { m.keyPressed (juce::KeyPress (juce::KeyPress::F6Key)); }
        if (view == "piano") { m.app.showPianoRoll (m.app.engine.project.channels.back()->id); }
        juce::Timer::callAfterDelay (600, [this, path, view]
        {
            auto& main = window->main();
            juce::Component* target = &main;
            std::unique_ptr<CuEditor> eq;
            if (view == "eq")
            {
                eq = std::make_unique<CuEditor> (*static_cast<CuPlugin*> (main.app.engine.project.inserts[0]->slots[0].proc.get()));
                target = eq.get();
            }
            auto img = target->createComponentSnapshot (target->getLocalBounds());
            juce::File f (path);
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
            quit();
        });
    }
    void shutdown() override { window = nullptr; }
    void systemRequestedQuit() override { quit(); }
    std::unique_ptr<Window> window;
};

START_JUCE_APPLICATION (CheckupApplication)
