#pragma once

#include <juce_data_structures/juce_data_structures.h>
#include <atomic>

namespace mgf
{
    // Ustawienia wspólne dla wszystkich instancji (menu zębatki)
    class GlobalSettings
    {
    public:
        enum Key { tooltips = 0, freqCursor, highContrast, keysBD, keyNav, renderUltra, lowLatAll, listenOnDrag, listenUseDelta, kNumKeys };

        GlobalSettings()
        {
            juce::PropertiesFile::Options o;
            o.applicationName = "Mateo GFiltr Pro";
            o.filenameSuffix = ".settings";
            o.folderName = "Mateo";
            o.osxLibrarySubFolder = "Application Support";
            file = std::make_unique<juce::PropertiesFile> (o);
            for (int i = 0; i < kNumKeys; ++i) values[i].store (file->getBoolValue (name ((Key) i), defaultFor ((Key) i)));
        }

        bool get (Key k) const noexcept { return values[k].load (std::memory_order_relaxed); }
        void set (Key k, bool v)
        {
            values[k].store (v);
            file->setValue (name (k), v);
            file->saveIfNeeded();
        }

    private:
        static const char* name (Key k)
        {
            static const char* n[] = { "tooltips", "freqCursor", "highContrast", "keysBD", "keyNav", "renderUltra", "lowLatAll", "listenOnDrag", "listenUseDelta" };
            return n[k];
        }
        static bool defaultFor (Key k) { return k == tooltips || k == listenUseDelta; }

        std::unique_ptr<juce::PropertiesFile> file;
        std::atomic<bool> values[kNumKeys];
    };
}
