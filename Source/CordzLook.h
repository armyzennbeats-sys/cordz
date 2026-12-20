#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// CORDZ brand: concrete, bronze, and blue means live.
namespace cz
{
    const juce::Colour blue      { 0xff1f5bff };
    const juce::Colour blueHi    { 0xff4f86ff };
    const juce::Colour blueGlow  { 0xff2f6bff };
    const juce::Colour bronzeHi  { 0xffd39a5e };
    const juce::Colour bronze    { 0xffb07a44 };
    const juce::Colour bronzeLo  { 0xff7a4e26 };
    const juce::Colour ink       { 0xff1d1e21 };   // dark text on concrete / bronze
    const juce::Colour inkSoft   { 0xff3a3b3f };
    const juce::Colour display   { 0xff070a10 };
    const juce::Colour header    { 0xff222327 };
    const juce::Colour text      { 0xffe8eaf0 };
    const juce::Colour dim       { 0xff8a8f9c };

    inline juce::Font mono (float size, bool bold = true, float spacing = 0.14f)
    {
        return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size,
                                              bold ? juce::Font::bold : juce::Font::plain))
                   .withExtraKerningFactor (spacing);
    }
    inline juce::Font sans (float size, bool bold = false)
    {
        return juce::Font (juce::FontOptions (size, bold ? juce::Font::bold : juce::Font::plain));
    }
    inline juce::Font fat (float size)
    {
        return juce::Font (juce::FontOptions (size, juce::Font::bold)).withExtraKerningFactor (-0.02f);
    }

    // Concrete: layered value noise, made once
    inline juce::Image makeConcrete (int w, int h)
    {
        juce::Image img (juce::Image::RGB, w, h, false);
        {
            juce::Graphics g (img);
            g.fillAll (juce::Colour (0xff7c7e80));
            juce::Random rng (77);
            const int cells[] = { 6, 14, 34, 90 };
            const float alphas[] = { 0.5f, 0.35f, 0.2f, 0.1f };
            for (int o = 0; o < 4; ++o)
            {
                const int cw = cells[o] * w / 600 + 2, ch = juce::jmax (2, cells[o] * h / 600 + 2);
                juce::Image n (juce::Image::ARGB, cw, ch, true);
                for (int y = 0; y < ch; ++y)
                    for (int x = 0; x < cw; ++x)
                    {
                        const float v = rng.nextFloat();
                        n.setPixelAt (x, y, juce::Colour::greyLevel (v).withAlpha (alphas[o]));
                    }
                g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
                g.drawImage (n, 0, 0, w, h, 0, 0, cw, ch);
            }
        }
        // fine grain + pull everything toward a mid concrete grey
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::readWrite);
        juce::Random rng (99);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
            {
                auto c = bd.getPixelColour (x, y);
                float v = c.getBrightness();
                v = 0.50f + (v - 0.5f) * 0.26f + (rng.nextFloat() - 0.5f) * 0.045f;
                if (rng.nextInt (900) == 0) v -= 0.12f;   // pits
                bd.setPixelColour (x, y, juce::Colour::fromFloatRGBA (v * 1.0f, v * 1.01f, v * 1.03f, 1.0f));
            }
        return img;
    }

    inline void drawScrew (juce::Graphics& g, juce::Point<float> c, float r, float angle = 0.6f)
    {
        juce::ColourGradient grad (bronzeHi, c.x - r, c.y - r, bronzeLo, c.x + r, c.y + r, false);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.x - r, c.y - r + 1.5f, 2 * r, 2 * r);
        g.setGradientFill (grad);
        g.fillEllipse (c.x - r, c.y - r, 2 * r, 2 * r);
        g.setColour (ink.withAlpha (0.8f));
        const float dx = std::cos (angle) * r * 0.7f, dy = std::sin (angle) * r * 0.7f;
        g.drawLine (c.x - dx, c.y - dy, c.x + dx, c.y + dy, 2.0f);
    }

    // Recessed panel on the concrete with a title row (blue dash + spaced mono title)
    inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title)
    {
        g.setColour (juce::Colours::white.withAlpha (0.05f));
        g.fillRoundedRectangle (r, 14.0f);
        g.setColour (juce::Colours::black.withAlpha (0.18f));
        g.drawRoundedRectangle (r.reduced (0.5f), 14.0f, 1.5f);
        g.setColour (juce::Colours::white.withAlpha (0.10f));
        g.drawRoundedRectangle (r.reduced (2.0f).translated (0, 1.0f), 13.0f, 1.0f);
        if (title.isNotEmpty())
        {
            g.setColour (blue);
            g.fillRoundedRectangle (r.getX() + 22, r.getY() + 30, 20, 4, 2);
            g.setColour (ink);
            g.setFont (mono (17.0f));
            g.drawText (title, (int) r.getX() + 52, (int) r.getY() + 18, 400, 28, juce::Justification::centredLeft);
        }
    }

    inline void drawBronzeBox (juce::Graphics& g, juce::Rectangle<float> r, float corner, bool lit, bool pressed = false)
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0, pressed ? 1.5f : 4.0f), corner);
        if (lit)
        {
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (blueGlow.withAlpha (0.10f * (float) i));
                g.fillRoundedRectangle (r.expanded (2.0f * (float) (4 - i)), corner + 3);
            }
            juce::ColourGradient grad (blueHi, r.getX(), r.getY(), blue.darker (0.15f), r.getX(), r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (r, corner);
            g.setColour (juce::Colour (0xff9fbcff).withAlpha (0.9f));
            g.drawRoundedRectangle (r.reduced (1.0f), corner, 1.6f);
        }
        else
        {
            juce::ColourGradient grad (bronzeHi, r.getX(), r.getY(), bronzeLo, r.getX(), r.getBottom(), false);
            grad.addColour (0.55, bronze);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (r, corner);
            // brushed streaks
            juce::Random rng ((juce::int64) (r.getX() * 13 + r.getY()));
            for (int i = 0; i < (int) (r.getHeight() / 3); ++i)
            {
                const float y = r.getY() + 3 + rng.nextFloat() * (r.getHeight() - 6);
                g.setColour (juce::Colours::white.withAlpha (0.03f + rng.nextFloat() * 0.04f));
                g.drawHorizontalLine ((int) y, r.getX() + corner * 0.5f, r.getRight() - corner * 0.5f);
            }
            g.setColour (juce::Colours::white.withAlpha (0.28f));
            g.drawLine (r.getX() + corner, r.getY() + 1.2f, r.getRight() - corner, r.getY() + 1.2f, 1.2f);
            g.setColour (bronzeLo.darker (0.4f));
            g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);
        }
    }

    // Bronze knob with a blue value arc
    inline void drawKnob (juce::Graphics& g, juce::Rectangle<float> area, float pos, bool big)
    {
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        const auto c = area.getCentre();
        const float a0 = juce::MathConstants<float>::pi * 1.2f, a1 = juce::MathConstants<float>::pi * 2.8f;
        const float ang = a0 + pos * (a1 - a0);
        const float arcR = r - 3.0f, arcW = big ? 6.0f : 4.5f;

        juce::Path track; track.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, a1, true);
        g.setColour (ink.withAlpha (0.55f));
        g.strokePath (track, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        juce::Path val; val.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, ang, true);
        g.setColour (blueGlow.withAlpha (0.35f));
        g.strokePath (val, juce::PathStrokeType (arcW + 5, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (blue);
        g.strokePath (val, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float kr = r - (big ? 16.0f : 12.0f);
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (c.x - kr, c.y - kr + 5, kr * 2, kr * 2);
        // knurled skirt
        g.setColour (bronzeLo.darker (0.3f));
        g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        const int teeth = big ? 60 : 40;
        for (int i = 0; i < teeth; ++i)
        {
            const float t = juce::MathConstants<float>::twoPi * (float) i / (float) teeth;
            g.setColour ((i % 2 ? bronze : bronzeLo).withAlpha (0.9f));
            g.drawLine (c.x + std::cos (t) * (kr - 6), c.y + std::sin (t) * (kr - 6), c.x + std::cos (t) * kr, c.y + std::sin (t) * kr, 2.0f);
        }
        const float cr = kr - (big ? 10.0f : 7.0f);
        juce::ColourGradient cap (bronzeHi.brighter (0.15f), c.x - cr * 0.5f, c.y - cr * 0.7f, bronzeLo, c.x + cr * 0.6f, c.y + cr, true);
        g.setGradientFill (cap);
        g.fillEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2);
        g.setColour (bronzeLo.darker (0.5f));
        g.drawEllipse (c.x - cr, c.y - cr, cr * 2, cr * 2, 1.0f);
        // pointer
        const float px = std::sin (ang), py = -std::cos (ang);
        g.setColour (ink);
        g.drawLine (c.x + px * cr * 0.25f, c.y + py * cr * 0.25f, c.x + px * cr * 0.85f, c.y + py * cr * 0.85f, big ? 5.0f : 3.5f);
    }

    inline void drawPin (juce::Graphics& g, juce::Rectangle<float> r, bool on)
    {
        g.setColour (on ? blue : inkSoft.withAlpha (0.6f));
        const auto c = r.getCentre();
        juce::Path p;
        p.addRoundedRectangle (c.x - 5, c.y - 10, 10, 4, 1.5f);
        p.addRectangle (c.x - 3, c.y - 6, 6, 6);
        p.addTriangle (c.x - 8, c.y + 2, c.x + 8, c.y + 2, c.x, c.y - 2);
        p.addRectangle (c.x - 1, c.y + 2, 2, 9);
        g.fillPath (p);
    }
}

class CordzLook : public juce::LookAndFeel_V4
{
public:
    CordzLook()
    {
        setColour (juce::PopupMenu::backgroundColourId, cz::header);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, cz::blue);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::PopupMenu::textColourId, cz::text);
        setColour (juce::TextEditor::backgroundColourId, cz::display);
        setColour (juce::TextEditor::textColourId, cz::text);
        setColour (juce::TextEditor::outlineColourId, cz::bronzeLo);
        setColour (juce::TextEditor::focusedOutlineColourId, cz::blue);
        setColour (juce::CaretComponent::caretColourId, cz::blueHi);
        setColour (juce::TooltipWindow::backgroundColourId, cz::header);
        setColour (juce::TooltipWindow::textColourId, cz::text);
        setColour (juce::AlertWindow::backgroundColourId, cz::header);
        setColour (juce::AlertWindow::textColourId, cz::text);
    }
    juce::Font getPopupMenuFont() override { return cz::sans (15.0f); }
};
