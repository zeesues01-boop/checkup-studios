#pragma once
#include "Engine.h"
#include <cstdlib>

// VST3 scanning happens in a separate copy of the app, one plugin at a time, so a plugin
// that hangs or crashes while being loaded cannot take the main window down with it.

// The child side: load one plugin, write what it contains, leave.
inline void scanOnePlugin (const juce::String& plugin, const juce::File& result)
{
    juce::VST3PluginFormat format;
    juce::OwnedArray<juce::PluginDescription> found;
    format.findAllTypesForFile (found, plugin);
    juce::XmlElement root ("scan");
    for (auto* d : found) root.addChildElement (d->createXml().release());
    root.writeTo (result);
}

class PluginScanner : public juce::Thread
{
public:
    // With no files given, every plugin in the search folders is scanned.
    PluginScanner (PluginHost& h, juce::StringArray only = {}, int timeoutMs = 60000)
        : juce::Thread ("plugin scan"), host (h), files (std::move (only)), folders (h.searchPath()), timeout (timeoutMs)
    {
        startThread();
    }
    ~PluginScanner() override { stopThread (8000); }

    juce::String current() const { const juce::ScopedLock sl (textLock); return name; }
    std::atomic<int> done { 0 }, total { 0 }, skipped { 0 };

    void run() override
    {
        juce::VST3PluginFormat format;
        if (files.isEmpty()) files = format.searchPathsForPlugins (folders, true, false);
        total = files.size();
        for (auto& f : files)
        {
            if (threadShouldExit()) return;
            { const juce::ScopedLock sl (textLock); name = juce::File::createFileWithoutCheckingPath (f).getFileName(); }
            if (! host.list.getBlacklistedFiles().contains (f) && ! host.list.isListingUpToDate (f, format)) scan (f);
            ++done;
        }
    }

private:
    PluginHost& host;
    juce::StringArray files;
    juce::FileSearchPath folders;
    int timeout;
    juce::CriticalSection textLock;
    juce::String name;

    void scan (const juce::String& plugin)
    {
        const juce::TemporaryFile result (".xml");
        juce::ChildProcess child;
        const juce::StringArray command { juce::File::getSpecialLocation (juce::File::currentExecutableFile).getFullPathName(),
                                          "--scan-plugin", plugin, result.getFile().getFullPathName() };
        if (! child.start (command, 0)) return;
        const auto started = juce::Time::getMillisecondCounter();
        while (child.isRunning())
        {
            if (threadShouldExit()) { child.kill(); return; }    // stopped by the user: not the plugin's fault
            if (juce::Time::getMillisecondCounter() - started > (juce::uint32) timeout) { child.kill(); break; }
            wait (30);
        }
        if (auto xml = juce::parseXML (result.getFile()))
        {
            for (auto* e : xml->getChildIterator())
            {
                juce::PluginDescription d;
                if (d.loadFromXml (*e)) host.list.addType (d);
            }
        }
        else    // hung or crashed: remember it and don't try again
        {
            host.list.addToBlacklist (plugin);
            ++skipped;
        }
    }
};
