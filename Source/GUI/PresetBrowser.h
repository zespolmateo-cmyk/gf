#pragma once

#include "Controls.h"

namespace mgf
{
    class PresetBrowser;

    class PresetList : public juce::Component
    {
    public:
        explicit PresetList (PresetBrowser& b) : browser (b) {}
        void paint (juce::Graphics&) override;
        void mouseMove (const juce::MouseEvent&) override;
        void mouseExit (const juce::MouseEvent&) override { hover = -1; repaint(); }
        void mouseDown (const juce::MouseEvent&) override;
        void mouseDoubleClick (const juce::MouseEvent&) override;
        static constexpr int rowH = 40;
        int hover = -1;
    private:
        PresetBrowser& browser;
    };

    // okno edycji/zapisu presetu
    class PresetInfoDialog : public juce::Component
    {
    public:
        PresetInfoDialog();
        void open (const juce::String& title, const juce::String& name, const juce::String& category, const juce::String& desc,
                   bool fav, bool def, bool nameEditable, std::function<void (juce::String, juce::String, juce::String, bool, bool)> onOk);
        void paint (juce::Graphics&) override;
        void resized() override;
        bool keyPressed (const juce::KeyPress&) override;
    private:
        void ok();
        juce::String title;
        juce::TextEditor name, desc;
        juce::ComboBox category;
        juce::ToggleButton fav, def;
        juce::TextButton okB, cancelB;
        std::function<void (juce::String, juce::String, juce::String, bool, bool)> callback;
    };

    class PresetBrowser : public juce::Component
    {
    public:
        explicit PresetBrowser (UIContext& ctx);
        void open();
        void close();
        void paint (juce::Graphics&) override;
        void paintOverChildren (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent&) override;
        void mouseMove (const juce::MouseEvent&) override { repaint(); }
        bool keyPressed (const juce::KeyPress&) override;
        void refilter();
        void loadRow (int row, bool closeAfter);
        void showOptions (int row, juce::Point<int> screenPos);
        void toggleFavourite (int row);
        void openSaveAs();

        UIContext& ctx;
        juce::Array<int> visible;      // indeksy presetów w bieżącym filtrze
        int selected = -1;             // indeks presetu podglądu
        std::function<void()> onClosed;

    private:
        void showFolderMenu();
        void editInfo();
        void save();
        juce::Rectangle<float> catRow (int i) const;
        juce::Rectangle<float> filterPill (int i) const;
        juce::Rectangle<float> topButton (int i) const;
        int category = 0;              // 0 = wszystkie
        int filter = 0;                // 0 wszystkie, 1 fabryczne, 2 użytkownika, 3 ulubione
        juce::TextEditor search;
        juce::Viewport view;
        PresetList list { *this };
        PresetInfoDialog dialog;
        juce::Rectangle<float> leftCol, listArea, preview, previewGraph, closeBtn, folderBtn, editBtn, delBtn;
        std::unique_ptr<juce::FileChooser> chooser;
    };
}
