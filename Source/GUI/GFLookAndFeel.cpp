#include "GFLookAndFeel.h"

namespace mgf
{
    using namespace juce;

    GFLookAndFeel::GFLookAndFeel() { refreshColours(); }

    void GFLookAndFeel::refreshColours()
    {
        const auto menuBg = Pal::highContrast ? Colour (0xff1b2038) : Colour (0xfff3f2ff);
        setColour (PopupMenu::backgroundColourId, menuBg);
        setColour (PopupMenu::textColourId, Pal::ink());
        setColour (PopupMenu::headerTextColourId, Pal::accent());
        setColour (PopupMenu::highlightedBackgroundColourId, Pal::accent());
        setColour (PopupMenu::highlightedTextColourId, Colours::white);
        setColour (TextButton::textColourOffId, Pal::ink());
        setColour (TextButton::textColourOnId, Colours::white);
        setColour (Label::textColourId, Pal::ink());
        setColour (TooltipWindow::textColourId, Pal::ink());
        setColour (TextEditor::textColourId, Pal::ink());
        setColour (TextEditor::backgroundColourId, Pal::box());
        setColour (TextEditor::highlightColourId, Pal::accent().withAlpha (0.4f));
        setColour (TextEditor::highlightedTextColourId, Pal::ink());
        setColour (CaretComponent::caretColourId, Pal::accent());
        setColour (ListBox::backgroundColourId, Colours::transparentBlack);
        setColour (AlertWindow::backgroundColourId, menuBg);
        setColour (AlertWindow::textColourId, Pal::ink());
        setColour (AlertWindow::outlineColourId, Pal::accent());
        setColour (ScrollBar::thumbColourId, Pal::accent());
        setColour (ComboBox::textColourId, Pal::ink());
        setColour (ComboBox::backgroundColourId, Pal::box());
        setColour (ComboBox::outlineColourId, Colours::transparentBlack);
        setColour (ComboBox::arrowColourId, Pal::ink());
        setColour (BubbleComponent::backgroundColourId, menuBg);
        setColour (BubbleComponent::outlineColourId, Pal::accent());
    }

    void GFLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
    {
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        const float corner = r.getHeight() * 0.5f;
        g.setColour (Colours::black.withAlpha (0.08f));
        g.fillRoundedRectangle (r.translated (0.0f, down ? 0.5f : 1.5f), corner);
        const bool on = b.getToggleState();
        Colour fill = on ? Pal::knob() : (over ? Pal::boxHi() : Pal::box());
        g.setColour (fill);
        g.fillRoundedRectangle (down ? r.translated (0.0f, 0.8f) : r, corner);
        g.setColour (Colours::white.withAlpha (Pal::highContrast ? 0.15f : 0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
    }

    void GFLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool, bool down)
    {
        g.setFont (getTextButtonFont (b, b.getHeight()));
        g.setColour (b.getToggleState() ? Colours::white : Pal::ink());
        g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0).translated (0, down ? 1 : 0), Justification::centred, 1, 0.8f);
    }

    Font GFLookAndFeel::getTextButtonFont (TextButton&, int h) { return uiFont (jmin (16.0f, (float) h * 0.5f)); }
    Font GFLookAndFeel::getPopupMenuFont() { return uiFont (15.0f); }

    void GFLookAndFeel::drawPopupMenuBackground (Graphics& g, int w, int h)
    {
        g.fillAll (findColour (PopupMenu::backgroundColourId));
        ColourGradient sheen (Pal::accent().withAlpha (0.06f), 0.0f, 0.0f, Pal::accent2().withAlpha (0.06f), (float) w, (float) h, false);
        g.setGradientFill (sheen);
        g.fillAll();
        g.setColour (Pal::accent().withAlpha (0.4f));
        g.drawRect (0, 0, w, h, 1);
    }

    void GFLookAndFeel::drawPopupMenuItem (Graphics& g, const Rectangle<int>& area, bool isSeparator, bool isActive, bool isHighlighted,
                                           bool isTicked, bool hasSubMenu, const String& text, const String& shortcutKeyText,
                                           const Drawable* icon, const Colour* textColour)
    {
        if (isSeparator)
        {
            g.setColour (Pal::inkDim().withAlpha (0.3f));
            g.fillRect (area.reduced (10, 0).withHeight (1).withY (area.getCentreY()));
            return;
        }
        auto r = area.reduced (4, 1);
        if (isHighlighted && isActive)
        {
            g.setColour (Pal::accent());
            g.fillRoundedRectangle (r.toFloat(), 6.0f);
        }
        const auto col = isHighlighted && isActive ? Colours::white : (textColour != nullptr ? *textColour : Pal::ink()).withAlpha (isActive ? 1.0f : 0.4f);
        g.setColour (col);
        g.setFont (getPopupMenuFont());
        auto tr = r.reduced (10, 0);
        auto tickArea = tr.removeFromLeft (20);
        if (isTicked)
        {
            Path p;
            const auto c = tickArea.toFloat().getCentre();
            p.startNewSubPath (c.x - 5.0f, c.y); p.lineTo (c.x - 1.5f, c.y + 4.0f); p.lineTo (c.x + 6.0f, c.y - 5.0f);
            g.strokePath (p, PathStrokeType (2.0f));
        }
        if (icon != nullptr) icon->drawWithin (g, tickArea.toFloat(), RectanglePlacement::centred, 1.0f);
        g.drawFittedText (text, tr, Justification::centredLeft, 1);
        if (shortcutKeyText.isNotEmpty())
        {
            g.setFont (uiFont (13.0f));
            g.drawText (shortcutKeyText, tr, Justification::centredRight);
        }
        if (hasSubMenu)
        {
            Path p;
            const float x = (float) tr.getRight() - 6.0f, y = (float) tr.getCentreY();
            p.addTriangle (x - 4.0f, y - 4.0f, x - 4.0f, y + 4.0f, x + 1.0f, y);
            g.fillPath (p);
        }
    }

    void GFLookAndFeel::drawPopupMenuSectionHeader (Graphics& g, const Rectangle<int>& area, const String& name)
    {
        g.setFont (uiFont (13.5f, true));
        g.setColour (Pal::accent());
        g.drawFittedText (name, area.reduced (14, 0), Justification::bottomLeft, 1);
    }

    void GFLookAndFeel::drawTooltip (Graphics& g, const String& text, int w, int h)
    {
        auto r = Rectangle<float> (0, 0, (float) w, (float) h);
        g.setColour (Pal::highContrast ? Colour (0xff1b2038) : Colour (0xfffbfaff));
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (Pal::accent().withAlpha (0.6f));
        g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
        g.setColour (Pal::ink());
        g.setFont (uiFont (14.0f));
        g.drawFittedText (text, Rectangle<int> (0, 0, w, h).reduced (10, 6), Justification::centredLeft, 6);
    }

    Rectangle<int> GFLookAndFeel::getTooltipBounds (const String& text, Point<int> pos, Rectangle<int> parent)
    {
        const int w = jmin (380, (int) GlyphArrangement::getStringWidth (uiFont (14.0f), text) + 24);
        const int lines = jmax (1, (int) std::ceil (GlyphArrangement::getStringWidth (uiFont (14.0f), text) / (float) jmax (1, w - 20)));
        const int h = 14 + lines * 18;
        return Rectangle<int> (pos.x + 14, pos.y + 18, w, h).constrainedWithin (parent);
    }

    void GFLookAndFeel::drawScrollbar (Graphics& g, ScrollBar&, int x, int y, int w, int h, bool vertical, int ts, int tsz, bool over, bool)
    {
        auto thumb = vertical ? Rectangle<float> ((float) x + 2.0f, (float) ts, (float) w - 4.0f, (float) tsz)
                              : Rectangle<float> ((float) ts, (float) y + 2.0f, (float) tsz, (float) h - 4.0f);
        g.setColour (Pal::inkDim().withAlpha (0.12f));
        g.fillRoundedRectangle (Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (2.0f), 3.0f);
        g.setColour (Pal::accent().withAlpha (over ? 0.8f : 0.55f));
        g.fillRoundedRectangle (thumb, 3.0f);
    }

    void GFLookAndFeel::fillTextEditorBackground (Graphics& g, int w, int h, TextEditor&)
    {
        g.setColour (Pal::boxHi());
        g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 6.0f);
    }

    void GFLookAndFeel::drawTextEditorOutline (Graphics& g, int w, int h, TextEditor& e)
    {
        g.setColour (e.hasKeyboardFocus (true) ? Pal::accent() : Pal::inkDim().withAlpha (0.4f));
        g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 6.0f, 1.2f);
    }

    void GFLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
    {
        drawValueBox (g, Rectangle<float> (0, 0, (float) w, (float) h), {}, false, false);
        drawIcon (g, Icon::down, Rectangle<float> ((float) w - 22.0f, 0.0f, 18.0f, (float) h), Pal::ink());
    }

    Font GFLookAndFeel::getComboBoxFont (ComboBox&) { return uiFont (15.0f); }
}
