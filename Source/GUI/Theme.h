#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "Common/Params.h"

namespace mgf
{
    // Paleta: pastelowa, kolorowa (oraz wariant wysokiego kontrastu)
    struct Pal
    {
        static bool highContrast;
        static juce::Colour bgA();        // tło - lewa góra
        static juce::Colour bgB();        // tło - prawy dół
        static juce::Colour module();     // moduł 3D
        static juce::Colour ink();        // tekst główny
        static juce::Colour inkDim();     // tekst pomocniczy
        static juce::Colour box();        // pole wartości
        static juce::Colour boxHi();
        static juce::Colour knob();       // gałka
        static juce::Colour graphTop();
        static juce::Colour graphMid();
        static juce::Colour accent();     // fiolet
        static juce::Colour accent2();    // błękit
        static juce::Colour track();
        static juce::Colour rainbow (float t);    // kolorowa skala 0..1 (pastel)
        static juce::Colour scale (float t);      // skala pokręteł 0..1
    };

    juce::Font uiFont (float h, bool bold = false);
    juce::Point<float> angleDir (float a);

    void fillAngularMetal (juce::Graphics&, juce::Point<float> c, float r, float base, float amp, juce::Colour tint = juce::Colours::white);
    void drawMLogo (juce::Graphics&, juce::Rectangle<float> area, float shine);
    void drawScrew (juce::Graphics&, juce::Point<float> c, float r, float angle);
    void drawWoodFrame (juce::Graphics&, juce::Rectangle<float> outer, float thickness);

    void drawBackground (juce::Graphics&, juce::Rectangle<float> r, float time);
    void drawModule (juce::Graphics&, juce::Rectangle<float> r, float corner, float lift = 1.0f, juce::Colour tint = juce::Colours::transparentBlack);
    void drawInset (juce::Graphics&, juce::Rectangle<float> r, float corner);
    void drawSectionTitle (juce::Graphics&, juce::Rectangle<float> r, const juce::String& text, juce::Colour c);
    void drawKnob3D (juce::Graphics&, juce::Point<float> c, float R, float t, bool bipolar, bool hover, float glow = 0.0f);
    void drawValueBox (juce::Graphics&, juce::Rectangle<float> r, const juce::String& text, bool hover, bool focused, float fontH = 15.0f);
    void drawGlow (juce::Graphics&, juce::Rectangle<float> r, juce::Colour c, float radius);

    enum class Icon { power, headphones, trash, undo, redo, gear, help, resize, lockOpen, lockClosed, heart, heartEmpty,
                      pin, folder, close, search, left, right, down, delta, user, dots, ai, collapse, expand };
    void drawIcon (juce::Graphics&, Icon icon, juce::Rectangle<float> r, juce::Colour c, float stroke = 1.8f);
    void drawShapeIcon (juce::Graphics&, int shape, juce::Rectangle<float> r, juce::Colour c, float stroke = 2.0f);
}
