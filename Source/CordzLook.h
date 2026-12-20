#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// CORDZ brand: graphite, smoked acrylic, see-through cables with copper cores.
// Blue means live: anything carrying signal lights up.
namespace cz
{
    const juce::Colour blue      { 0xff1f5bff };
    const juce::Colour blueHi    { 0xff5a8dff };
    const juce::Colour blueGlow  { 0xff2f6bff };
    const juce::Colour bronzeHi  { 0xffe0a96c };
    const juce::Colour bronze    { 0xffb07a44 };
    const juce::Colour bronzeLo  { 0xff6e4522 };
    const juce::Colour ink       { 0xffdfe2ea };   // main text on the dark hardware
    const juce::Colour inkSoft   { 0xff858a96 };   // secondary text
    const juce::Colour display   { 0xff05070b };
    const juce::Colour header    { 0xff0d0e11 };
    const juce::Colour text      { 0xffe8eaf0 };
    const juce::Colour dim       { 0xff8a8f9c };
    const juce::Colour graphite  { 0xff131417 };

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

    //==========================================================================
    // Background: graphite with fine grain, a dot grid and faint circuit traces, made once
    inline juce::Image makeBackground (int w, int h)
    {
        juce::Image img (juce::Image::RGB, w, h, false);
        {
            juce::Graphics g (img);
            juce::ColourGradient rg (juce::Colour (0xff1b1c20), w * 0.45f, h * 0.35f, juce::Colour (0xff09090b), 0, (float) h, true);
            g.setGradientFill (rg);
            g.fillAll();
            g.setColour (juce::Colours::white.withAlpha (0.035f));
            for (int y = 12; y < h; y += 24) for (int x = 12; x < w; x += 24) g.fillRect (x, y, 1, 1);
            juce::Random rng (4242);
            for (int t = 0; t < 70; ++t)
            {
                float x = (float) (rng.nextInt (w / 24) * 24 + 12), y = (float) (rng.nextInt (h / 24) * 24 + 12);
                juce::Path p; p.startNewSubPath (x, y);
                int dir = rng.nextInt (4);
                const int segs = 2 + rng.nextInt (5);
                const float dx[] = { 1, 0, -1, 0 }, dy[] = { 0, 1, 0, -1 };
                for (int s = 0; s < segs; ++s)
                {
                    const float len = (float) (24 * (2 + rng.nextInt (8)));
                    x += dx[dir] * len; y += dy[dir] * len;
                    p.lineTo (x, y);
                    if (rng.nextBool()) { x += (dx[dir] + dx[(dir + 1) % 4]) * 24; y += (dy[dir] + dy[(dir + 1) % 4]) * 24; p.lineTo (x, y); }
                    dir = (dir + (rng.nextBool() ? 1 : 3)) % 4;
                }
                g.setColour (rng.nextInt (5) == 0 ? blue.withAlpha (0.08f) : bronze.withAlpha (0.08f));
                g.strokePath (p, juce::PathStrokeType (1.6f));
                g.drawEllipse (x - 3, y - 3, 6, 6, 1.4f);
            }
        }
        juce::Image::BitmapData bd (img, juce::Image::BitmapData::readWrite);
        juce::Random rng (99);
        for (int y = 0; y < h; ++y)
        {
            auto* row = bd.getLinePointer (y);
            for (int x = 0; x < w; ++x)
            {
                auto* px = row + x * bd.pixelStride;
                const int n = rng.nextInt (7) - 3;
                for (int c = 0; c < 3; ++c) px[c] = (juce::uint8) juce::jlimit (0, 255, (int) px[c] + n);
            }
        }
        return img;
    }

    // Hex standoff that holds the acrylic panels
    inline void drawScrew (juce::Graphics& g, juce::Point<float> c, float r, float angle = 0.6f)
    {
        juce::Path hex;
        for (int i = 0; i < 6; ++i)
        {
            const float a = angle + juce::MathConstants<float>::twoPi * (float) i / 6.0f;
            if (i == 0) hex.startNewSubPath (c.x + std::cos (a) * r, c.y + std::sin (a) * r);
            else hex.lineTo (c.x + std::cos (a) * r, c.y + std::sin (a) * r);
        }
        hex.closeSubPath();
        g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillPath (hex, juce::AffineTransform::translation (0, 1.5f));
        juce::ColourGradient grad (bronzeHi, c.x - r, c.y - r, bronzeLo, c.x + r, c.y + r, false);
        g.setGradientFill (grad); g.fillPath (hex);
        g.setColour (juce::Colour (0xff0b0b0d)); g.fillEllipse (c.x - r * 0.42f, c.y - r * 0.42f, r * 0.84f, r * 0.84f);
    }

    // Jack socket (panel titles)
    inline void drawSocket (juce::Graphics& g, juce::Point<float> c, float r, bool lit = false)
    {
        if (lit) { g.setColour (blueGlow.withAlpha (0.35f)); g.fillEllipse (c.x - r * 1.8f, c.y - r * 1.8f, r * 3.6f, r * 3.6f); }
        juce::ColourGradient grad (bronzeHi, c.x, c.y - r, bronzeLo, c.x, c.y + r, false);
        g.setGradientFill (grad); g.fillEllipse (c.x - r, c.y - r, r * 2, r * 2);
        g.setColour (lit ? blueHi : juce::Colour (0xff060607));
        g.fillEllipse (c.x - r * 0.5f, c.y - r * 0.5f, r, r);
    }

    // Smoked-acrylic panel with standoffs and a jack-labelled title
    inline void drawPanel (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& title, bool live = false)
    {
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRoundedRectangle (r.translated (0, 8).expanded (2), 18.0f);
        g.setColour (juce::Colour (0xff0c0d10).withAlpha (0.76f));
        g.fillRoundedRectangle (r, 16.0f);
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.07f), r.getX(), r.getY(), juce::Colours::white.withAlpha (0.0f), r.getX(), r.getY() + r.getHeight() * 0.55f, false);
        g.setGradientFill (sheen); g.fillRoundedRectangle (r, 16.0f);
        {
            juce::Graphics::ScopedSaveState s (g);
            juce::Path clip; clip.addRoundedRectangle (r, 16.0f); g.reduceClipRegion (clip);
            juce::Path streak;
            const float x0 = r.getX() + r.getWidth() * 0.62f;
            streak.addQuadrilateral (x0, r.getY(), x0 + 70, r.getY(), x0 - 120, r.getBottom(), x0 - 190, r.getBottom());
            g.setColour (juce::Colours::white.withAlpha (0.018f)); g.fillPath (streak);
        }
        g.setColour (juce::Colours::white.withAlpha (0.09f));
        g.drawRoundedRectangle (r.reduced (0.5f), 16.0f, 1.0f);
        juce::ColourGradient edge (juce::Colours::white.withAlpha (0.0f), r.getX() + 16, 0, juce::Colours::white.withAlpha (0.0f), r.getRight() - 16, 0, false);
        edge.addColour (0.3, juce::Colours::white.withAlpha (0.32f));
        edge.addColour (0.7, juce::Colours::white.withAlpha (0.18f));
        g.setGradientFill (edge); g.fillRect (r.getX() + 16, r.getY() + 0.5f, r.getWidth() - 32, 1.2f);
        for (auto p : { r.getTopLeft() + juce::Point<float> (12, 12), r.getTopRight() + juce::Point<float> (-12, 12),
                        r.getBottomLeft() + juce::Point<float> (12, -12), r.getBottomRight() + juce::Point<float> (-12, -12) })
            drawScrew (g, p, 4.5f, p.x * 0.07f);
        if (title.isNotEmpty())
        {
            drawSocket (g, { r.getX() + 32, r.getY() + 32 }, 6.5f, live);
            g.setColour (ink);
            g.setFont (mono (16.5f));
            g.drawText (title, (int) r.getX() + 48, (int) r.getY() + 18, 400, 28, juce::Justification::centredLeft);
        }
    }

    // Acrylic keycap with copper trim; lit = blue light from inside
    inline void drawBronzeBox (juce::Graphics& g, juce::Rectangle<float> r, float corner, bool lit, bool pressed = false)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f));
        g.fillRoundedRectangle (r.translated (0, pressed ? 1.0f : 3.5f), corner);
        if (lit)
        {
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (blueGlow.withAlpha (0.09f * (float) i));
                g.fillRoundedRectangle (r.expanded (2.5f * (float) (4 - i)), corner + 3);
            }
            juce::ColourGradient grad (blueHi, r.getX(), r.getY(), blue.darker (0.25f), r.getX(), r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (r, corner);
            g.setColour (juce::Colours::white.withAlpha (0.3f));
            g.fillRoundedRectangle (r.reduced (4).withHeight (r.getHeight() * 0.28f), corner * 0.7f);
            g.setColour (juce::Colour (0xffb7ccff));
            g.drawRoundedRectangle (r.reduced (0.6f), corner, 1.3f);
        }
        else
        {
            g.setColour (juce::Colour (0xff17181c).withAlpha (0.92f));
            g.fillRoundedRectangle (r, corner);
            juce::ColourGradient grad (juce::Colours::white.withAlpha (0.11f), r.getX(), r.getY(), juce::Colours::white.withAlpha (0.015f), r.getX(), r.getBottom(), false);
            g.setGradientFill (grad);
            g.fillRoundedRectangle (r, corner);
            juce::ColourGradient lip (bronze.withAlpha (0.0f), r.getX(), r.getBottom() - r.getHeight() * 0.4f, bronze.withAlpha (0.16f), r.getX(), r.getBottom(), false);
            g.setGradientFill (lip);
            g.fillRoundedRectangle (r, corner);
            g.setColour (bronze.withAlpha (0.55f));
            g.drawRoundedRectangle (r.reduced (0.6f), corner, 1.1f);
            g.setColour (juce::Colours::white.withAlpha (0.22f));
            g.drawLine (r.getX() + corner, r.getY() + 1.4f, r.getRight() - corner, r.getY() + 1.4f, 1.0f);
        }
    }

    // Brand core icon: ring with three dots
    inline void drawCore (juce::Graphics& g, juce::Point<float> c, float rad, juce::Colour col, float rot = 0.0f)
    {
        g.setColour (col);
        juce::Path ring; ring.addEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
        ring.addEllipse (c.x - rad * 0.74f, c.y - rad * 0.74f, rad * 1.48f, rad * 1.48f);
        ring.setUsingNonZeroWinding (false);
        g.fillPath (ring);
        const float dr = rad * 0.26f;
        for (int k = 0; k < 3; ++k)
        {
            const float a = rot + juce::MathConstants<float>::twoPi * (float) k / 3.0f - juce::MathConstants<float>::halfPi;
            g.fillEllipse (c.x + std::cos (a) * rad * 0.33f - dr, c.y + std::sin (a) * rad * 0.33f - dr, dr * 2, dr * 2);
        }
    }

    //==========================================================================
    // See-through cable: clear jacket, twisted copper core; live = blue light in the core
    inline void drawCable (juce::Graphics& g, const juce::Path& p, float live, float width = 13.0f, const std::vector<float>& pulses = {})
    {
        using PST = juce::PathStrokeType;
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.strokePath (p, PST (width + 4, PST::curved, PST::rounded), juce::AffineTransform::translation (0, 7));
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.strokePath (p, PST (width, PST::curved, PST::rounded));
        g.setColour (juce::Colour (0xff0a0b0e).withAlpha (0.72f));
        g.strokePath (p, PST (width - 3.0f, PST::curved, PST::rounded));
        const float core = width * 0.3f;
        juce::Path dashed;
        const float dash[] = { 3.0f, 3.0f };
        PST (core, PST::curved, PST::butt).createDashedStroke (dashed, p, dash, 2);
        g.setColour (bronzeLo); g.strokePath (p, PST (core, PST::curved, PST::rounded));
        g.setColour (bronzeHi.withAlpha (0.85f)); g.fillPath (dashed);
        if (live > 0.01f)
        {
            g.setColour (blueGlow.withAlpha (0.22f * live)); g.strokePath (p, PST (width + 10, PST::curved, PST::rounded));
            g.setColour (blueGlow.withAlpha (0.5f * live)); g.strokePath (p, PST (width - 3, PST::curved, PST::rounded));
            g.setColour (blueHi.withAlpha (live)); g.strokePath (p, PST (core + 0.5f, PST::curved, PST::rounded));
            const float len = p.getLength();
            for (float t : pulses)
            {
                const auto pt = p.getPointAlongPath (t * len);
                juce::ColourGradient rg (juce::Colours::white.withAlpha (0.95f * live), pt.x, pt.y, blueGlow.withAlpha (0.0f), pt.x + width * 1.6f, pt.y, true);
                g.setGradientFill (rg);
                g.fillEllipse (pt.x - width * 1.6f, pt.y - width * 1.6f, width * 3.2f, width * 3.2f);
            }
        }
        g.setColour (juce::Colours::white.withAlpha (0.2f));
        g.strokePath (p, PST (1.2f, PST::curved, PST::rounded), juce::AffineTransform::translation (0, -width * 0.32f));
    }

    // Plug at a cable end: clear body + copper collars; tip at (0,0) pointing along 'angle'
    inline void drawPlug (juce::Graphics& g, juce::Point<float> tip, float angle, float live)
    {
        juce::Graphics::ScopedSaveState s (g);
        g.addTransform (juce::AffineTransform::rotation (angle).translated (tip));
        g.setColour (juce::Colours::black.withAlpha (0.45f)); g.fillRoundedRectangle (-34, -6, 34, 18, 4);
        juce::ColourGradient metal (juce::Colour (0xffd9dce2), 0, -4, juce::Colour (0xff6c7078), 0, 4, false);
        g.setGradientFill (metal); g.fillRoundedRectangle (-6, -3.5f, 9, 7, 2.5f);
        g.setColour (juce::Colour (0xff121317).withAlpha (0.85f)); g.fillRoundedRectangle (-30, -8, 24, 16, 4);
        g.setColour (juce::Colours::white.withAlpha (0.12f)); g.fillRoundedRectangle (-30, -8, 24, 7, 4);
        g.setColour (juce::Colours::white.withAlpha (0.35f)); g.drawRoundedRectangle (-30, -8, 24, 16, 4, 1.0f);
        g.setColour (live > 0.01f ? blueHi.withAlpha (0.6f + 0.4f * live) : bronze.withAlpha (0.8f));
        g.fillRect (-26.0f, -2.0f, 18.0f, 4.0f);
        juce::ColourGradient cu (bronzeHi, 0, -8, bronzeLo, 0, 8, false);
        g.setGradientFill (cu);
        g.fillRoundedRectangle (-9, -6.5f, 4, 13, 1.5f);
        g.fillRoundedRectangle (-34, -6, 5, 12, 1.5f);
    }

    //==========================================================================
    // Knob: glass body with copper bezel; the value arc is a lit wire
    inline void drawKnob (juce::Graphics& g, juce::Rectangle<float> area, float pos, bool big)
    {
        const float r = juce::jmin (area.getWidth(), area.getHeight()) * 0.5f;
        const auto c = area.getCentre();
        const float a0 = juce::MathConstants<float>::pi * 1.2f, a1 = juce::MathConstants<float>::pi * 2.8f;
        const float ang = a0 + pos * (a1 - a0);
        const float arcR = r - 5.0f, arcW = big ? 9.0f : 7.0f;
        using PST = juce::PathStrokeType;

        juce::Path track; track.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, a1, true);
        g.setColour (juce::Colours::white.withAlpha (0.13f)); g.strokePath (track, PST (arcW, PST::curved, PST::rounded));
        g.setColour (juce::Colour (0xff08090b)); g.strokePath (track, PST (arcW - 3, PST::curved, PST::rounded));
        if (pos > 0.002f)
        {
            juce::Path val; val.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, ang, true);
            g.setColour (blueGlow.withAlpha (0.3f)); g.strokePath (val, PST (arcW + 7, PST::curved, PST::rounded));
            g.setColour (blue); g.strokePath (val, PST (arcW - 3, PST::curved, PST::rounded));
            g.setColour (juce::Colour (0xffc8d8ff)); g.strokePath (val, PST (1.6f, PST::curved, PST::rounded));
        }

        const float kr = r - (big ? 17.0f : 13.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (c.x - kr, c.y - kr + 6, kr * 2, kr * 2);
        juce::ColourGradient bez (bronzeHi, c.x, c.y - kr, bronzeLo, c.x, c.y + kr, false);
        g.setGradientFill (bez); g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
        const float br = kr - (big ? 4.0f : 3.0f);
        juce::ColourGradient body (juce::Colour (0xff2c2e34), c.x - br * 0.4f, c.y - br * 0.6f, juce::Colour (0xff0a0b0d), c.x + br * 0.5f, c.y + br, true);
        g.setGradientFill (body); g.fillEllipse (c.x - br, c.y - br, br * 2, br * 2);
        const int teeth = big ? 48 : 32;
        g.setColour (juce::Colours::white.withAlpha (0.07f));
        for (int i = 0; i < teeth; ++i)
        {
            const float t = juce::MathConstants<float>::twoPi * (float) i / (float) teeth;
            g.drawLine (c.x + std::cos (t) * (br - 5), c.y + std::sin (t) * (br - 5), c.x + std::cos (t) * br, c.y + std::sin (t) * br, 1.2f);
        }
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.16f), c.x, c.y - br, juce::Colours::white.withAlpha (0.0f), c.x, c.y, false);
        g.setGradientFill (gloss); g.fillEllipse (c.x - br * 0.8f, c.y - br * 0.95f, br * 1.6f, br * 1.1f);
        const float px = std::sin (ang), py = -std::cos (ang);
        g.setColour (blueGlow.withAlpha (0.45f));
        g.drawLine (c.x + px * br * 0.3f, c.y + py * br * 0.3f, c.x + px * br * 0.82f, c.y + py * br * 0.82f, big ? 8.0f : 6.0f);
        g.setColour (juce::Colour (0xffd5e1ff));
        g.drawLine (c.x + px * br * 0.3f, c.y + py * br * 0.3f, c.x + px * br * 0.82f, c.y + py * br * 0.82f, big ? 3.0f : 2.4f);
    }

    inline void drawPin (juce::Graphics& g, juce::Rectangle<float> r, bool on)
    {
        if (on) { g.setColour (blueGlow.withAlpha (0.3f)); g.fillEllipse (r.reduced (2)); }
        g.setColour (on ? blueHi : inkSoft.withAlpha (0.7f));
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
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff16171b));
        setColour (juce::PopupMenu::highlightedBackgroundColourId, cz::blue);
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::PopupMenu::textColourId, cz::text);
        setColour (juce::TextEditor::backgroundColourId, cz::display);
        setColour (juce::TextEditor::textColourId, cz::text);
        setColour (juce::TextEditor::outlineColourId, cz::bronze.withAlpha (0.5f));
        setColour (juce::TextEditor::focusedOutlineColourId, cz::blue);
        setColour (juce::CaretComponent::caretColourId, cz::blueHi);
        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff16171b));
        setColour (juce::TooltipWindow::textColourId, cz::text);
    }
    juce::Font getPopupMenuFont() override { return cz::sans (15.0f); }
};
