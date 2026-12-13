#pragma once

#include "Common/Params.h"

namespace mgf
{
    struct Preset
    {
        juce::String name, category, description;
        Values values {};
        bool factory = true;
        juce::File file;
    };

    class PresetLibrary
    {
    public:
        PresetLibrary();

        static juce::StringArray categories();
        static juce::String categoryTag (const juce::String& category);   // krótka etykieta (jak "misc")

        int size() const { return presets.size(); }
        const Preset& operator[] (int i) const { return presets.getReference (i); }
        int indexOf (const juce::String& name) const;

        // wartości presetu z zachowaniem stanu monitorowania i zablokowanych ustawień jakości
        Values valuesFor (int index, const Values& current, bool lockQuality, bool lockLowLat) const;

        // presety użytkownika
        juce::File userFolder() const;
        void rescanUser();
        juce::File saveUser (const juce::String& name, const juce::String& category, const juce::String& description, const Values& v);
        bool deleteUser (int index);
        bool updateInfo (int index, const juce::String& newCategory);
        static bool readPresetFile (const juce::File& f, Preset& out);

        // ulubione i preset domyślny
        bool isFavourite (const juce::String& name) const { return favourites.contains (name); }
        void setFavourite (const juce::String& name, bool on);
        juce::String getDefaultName() const { return defaultName; }
        void setDefaultName (const juce::String& n);

    private:
        void buildFactory();
        void loadMeta();
        void saveMeta() const;
        juce::Array<Preset> presets;
        int numFactory = 0;
        juce::StringArray favourites;
        juce::String defaultName;
    };
}
