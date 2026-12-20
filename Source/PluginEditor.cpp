#include "PluginEditor.h"
#include "BinaryData.h"

using namespace cordz;

namespace
{
    //==========================================================================
    // Tiny parameter handle used by every widget
    struct P
    {
        juce::RangedAudioParameter* p = nullptr;
        P() = default;
        P (juce::AudioProcessorValueTreeState& s, const char* id) : p (s.getParameter (id)) { jassert (p != nullptr); }
        float get() const   { return p->convertFrom0to1 (p->getValue()); }
        int   geti() const  { return juce::roundToInt (get()); }
        bool  on() const    { return get() > 0.5f; }
        float norm() const  { return p->getValue(); }
        void  set (float v) const { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture(); }
        void  setNorm (float n) const { p->setValueNotifyingHost (juce::jlimit (0.0f, 1.0f, n)); }
        juce::String text() const { return p->getCurrentValueAsText(); }
    };

    juce::String two (int n) { return juce::String (n).paddedLeft ('0', 2); }

    //==========================================================================
    class BronzeButton : public juce::Component
    {
    public:
        BronzeButton (juce::String t, std::function<bool()> litFn, std::function<void()> click, float fontSize = 16.0f)
            : text (std::move (t)), lit (std::move (litFn)), onClick (std::move (click)), size (fontSize)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }
        void paint (juce::Graphics& g) override
        {
            const bool l = lit ? lit() : false;
            cz::drawBronzeBox (g, getLocalBounds().toFloat().reduced (3.0f, 3.0f).withTrimmedBottom (2.0f), 7.0f, l, down);
            g.setColour (l ? juce::Colours::white : cz::ink);
            g.setFont (cz::mono (size));
            g.drawText (text, getLocalBounds().withTrimmedBottom (3).translated (0, down ? 1 : 0), juce::Justification::centred);
        }
        void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); }
        void mouseUp (const juce::MouseEvent& e) override
        {
            down = false; repaint();
            if (getLocalBounds().contains (e.getPosition()) && onClick) onClick();
        }
        juce::String text;
        std::function<bool()> lit;
        std::function<void()> onClick;
        float size;
    private:
        bool down = false;
    };

    // Small text tab used on dark headers/displays
    class TabButton : public juce::Component
    {
    public:
        TabButton (juce::String t, std::function<bool()> litFn, std::function<void()> click, bool onDark = true)
            : text (std::move (t)), lit (std::move (litFn)), onClick (std::move (click)), dark (onDark)
        { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
        void paint (juce::Graphics& g) override
        {
            const bool l = lit();
            auto r = getLocalBounds().toFloat().reduced (2.0f);
            if (l)
            {
                g.setColour (juce::Colours::white.withAlpha (dark ? 0.12f : 0.1f));
                g.fillRoundedRectangle (r, 6.0f);
                g.setColour (dark ? cz::blue : cz::bronze.withAlpha (0.7f));
                g.fillRoundedRectangle (r.getX() + r.getWidth() * 0.3f, r.getBottom() - 3.0f, r.getWidth() * 0.4f, 2.5f, 1.2f);
            }
            g.setColour (l ? juce::Colours::white : (dark ? cz::dim : cz::inkSoft));
            g.setFont (cz::mono (dark ? 17.0f : 14.0f));
            g.drawText (text, getLocalBounds(), juce::Justification::centred);
        }
        void mouseUp (const juce::MouseEvent& e) override { if (getLocalBounds().contains (e.getPosition())) onClick(); }
        juce::String text; std::function<bool()> lit; std::function<void()> onClick; bool dark;
    };

    //==========================================================================
    class Knob : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        Knob (P param, juce::String lbl, juce::String sub, bool isBig, bool showValue = false)
            : p (param), label (std::move (lbl)), sublabel (std::move (sub)), big (isBig), value (showValue)
        { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
        void paint (juce::Graphics& g) override
        {
            const float d = juce::jmin ((float) getWidth(), (float) getHeight() - textH());
            auto k = juce::Rectangle<float> (d, d).withCentre ({ getWidth() * 0.5f, d * 0.5f });
            cz::drawKnob (g, k, p.norm(), big);
            float y = d + 4;
            g.setColour (cz::ink);
            g.setFont (cz::mono (big ? 17.0f : 14.0f));
            g.drawText (label, 0, (int) y, getWidth(), 20, juce::Justification::centred);
            y += 19;
            g.setColour (cz::inkSoft.withAlpha (0.85f));
            g.setFont (cz::mono (11.5f, false));
            g.drawText (value || dragging ? p.text() : sublabel, 0, (int) y, getWidth(), 16, juce::Justification::centred);
        }
        float textH() const { return 42.0f; }
        void mouseDown (const juce::MouseEvent&) override { start = p.norm(); dragging = true; p.p->beginChangeGesture(); repaint(); }
        void mouseDrag (const juce::MouseEvent& e) override
        {
            const float sens = e.mods.isShiftDown() ? 1200.0f : 260.0f;
            p.setNorm (start - (float) e.getDistanceFromDragStartY() / sens + (float) e.getDistanceFromDragStartX() / (sens * 2));
            repaint();
        }
        void mouseUp (const juce::MouseEvent&) override { dragging = false; p.p->endChangeGesture(); repaint(); }
        void mouseDoubleClick (const juce::MouseEvent&) override { p.set (p.p->convertFrom0to1 (p.p->getDefaultValue())); repaint(); }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
        {
            p.p->beginChangeGesture(); p.setNorm (p.norm() + w.deltaY * 0.08f); p.p->endChangeGesture(); repaint();
        }
        P p; juce::String label, sublabel; bool big, value;
    private:
        float start = 0; bool dragging = false;
    };

    //==========================================================================
    class Panel : public juce::Component
    {
    public:
        explicit Panel (juce::String t) : title (std::move (t)) {}
        void paint (juce::Graphics& g) override { cz::drawPanel (g, getLocalBounds().toFloat(), title, live && live()); paintExtra (g); }
        std::function<bool()> live;
        virtual void paintExtra (juce::Graphics&) {}
        juce::String title;
    };

    //==========================================================================
    // SOUND panel
    class SoundPanel : public Panel
    {
    public:
        SoundPanel (CordzProcessor& pr, juce::PropertiesFile& s)
            : Panel ("SOUND"), proc (pr), props (s),
              chordSound (pr.apvts, "chord_sound"), bassSound (pr.apvts, "bass_sound"),
              chordVol (pr.apvts, "chord_vol"), bassVol (pr.apvts, "bass_vol"), bassOn (pr.apvts, "bass_on"),
              stock ("STOCK", [this] { return tab == 0; }, [this] { setTab (0); }, false),
              user  ("USER",  [this] { return tab == 1; }, [this] { setTab (1); }, false),
              saved ("SAVED", [this] { return tab == 2; }, [this] { setTab (2); }, false)
        {
            for (auto* t : { &stock, &user, &saved }) addAndMakeVisible (t);
            stock.setBounds (258, 19, 64, 28); user.setBounds (330, 19, 50, 28); saved.setBounds (386, 19, 60, 28);
            favs = juce::StringArray::fromTokens (props.getValue ("favourites"), "|", "");
            favs.removeEmptyStrings();
        }

        struct Row { juce::String label; juce::String name; std::function<void()> select; bool current; juce::String favKey; };

        std::vector<Row> rows() const
        {
            std::vector<Row> v;
            if (target == 0)
            {
                const auto list = proc.chordSoundList();
                const int cur = chordSound.geti();
                const auto curName = proc.currentChordSoundName();
                for (auto& r : list)
                {
                    const bool isCur = r.user ? (curName == r.name) : (r.index == cur && curName == r.name);
                    const juce::String key = (r.user ? "u:" : "c:") + r.name;
                    if ((tab == 0 && r.user) || (tab == 1 && ! r.user) || (tab == 2 && ! favs.contains (key))) continue;
                    auto* pr = &proc; auto ref = r;
                    v.push_back ({ r.user ? "U" + two (r.index + 1) : two (r.index + 1), r.name, [pr, ref] { pr->selectChordSound (ref); }, isCur, key });
                }
            }
            else
            {
                const auto& list = bassSounds();
                for (int i = 0; i < (int) list.size(); ++i)
                {
                    const juce::String key = "b:" + juce::String (list[(size_t) i].name);
                    if (tab == 1 || (tab == 2 && ! favs.contains (key))) continue;
                    auto bp = bassSound;
                    v.push_back ({ two (i + 1), list[(size_t) i].name, [bp, i] { bp.set ((float) i); }, i == bassSound.geti(), key });
                }
            }
            return v;
        }

        void paintExtra (juce::Graphics& g) override
        {
            // CHORD row
            drawRowLabel (g, 66, "CHORD", true, cz::blue);
            drawDisplay (g, chordRect, chordName(), chordVol.norm(), cz::blue, target == 0);
            // BASS row
            drawRowLabel (g, 160, "BASS", bassOn.on(), cz::bronze);
            const auto& bl = bassSounds();
            const int bi = juce::jlimit (0, (int) bl.size() - 1, bassSound.geti());
            drawDisplay (g, bassRect, two (bi + 1) + " " + bl[(size_t) bi].name, bassOn.on() ? bassVol.norm() : 0.0f, cz::bronze, target == 1);

            g.setColour (cz::ink.withAlpha (0.25f));
            for (int x = 21; x < 449; x += 6) g.drawHorizontalLine (248, (float) x, (float) x + 3);

            const auto rs = rows();
            const int perPage = 8;
            scroll = juce::jlimit (0, juce::jmax (0, ((int) rs.size() + 1) / 2 * 2 - perPage), scroll);
            if (rs.empty())
            {
                g.setColour (cz::inkSoft);
                g.setFont (cz::mono (13.0f, false));
                g.drawText (tab == 1 ? (target == 0 ? "NO USER SOUNDS YET - SAVE ONE ON THE EDIT PAGE" : "USER SOUNDS ARE CHORD SOUNDS")
                                     : "RIGHT-CLICK A SOUND TO SAVE IT HERE",
                            21, 280, 428, 40, juce::Justification::centred);
            }
            for (int i = 0; i < perPage && scroll + i < (int) rs.size(); ++i)
            {
                const auto& r = rs[(size_t) (scroll + i)];
                auto rr = rowRect (i);
                if (r.current)
                {
                    g.setColour (cz::blueGlow.withAlpha (0.3f)); g.fillRoundedRectangle (rr.toFloat().expanded (2), 5);
                    g.setColour (cz::blue); g.fillRoundedRectangle (rr.toFloat(), 4);
                }
                g.setFont (cz::mono (13.0f, false));
                g.setColour (r.current ? juce::Colours::white.withAlpha (0.8f) : cz::inkSoft.withAlpha (0.8f));
                g.drawText (r.label, rr.withWidth (34).translated (6, 0), juce::Justification::centredLeft);
                g.setFont (cz::sans (15.5f));
                g.setColour (r.current ? juce::Colours::white : cz::ink);
                g.drawText (r.name, rr.withTrimmedLeft (40), juce::Justification::centredLeft);
                if (favs.contains (r.favKey))
                {
                    g.setColour (r.current ? juce::Colours::white : cz::blue);
                    g.fillEllipse ((float) rr.getRight() - 12, (float) rr.getCentreY() - 3, 6, 6);
                }
            }
            if ((int) rs.size() > perPage)
            {
                const float frac = (float) perPage / (float) rs.size();
                const float maxS = (float) juce::jmax (1, ((int) rs.size() + 1) / 2 * 2 - perPage);
                const float h = 104.0f * frac, y = 262.0f + (104.0f - h) * (float) scroll / maxS;
                g.setColour (cz::ink.withAlpha (0.15f)); g.fillRoundedRectangle (455, 262, 4, 104, 2);
                g.setColour (cz::blue); g.fillRoundedRectangle (455, y, 4, h, 2);
            }
        }

        juce::String chordName() const
        {
            const auto list = proc.chordSoundList();
            const auto name = proc.currentChordSoundName();
            for (auto& r : list)
                if (r.name == name && (r.user || r.index == chordSound.geti()))
                    return (r.user ? "U" + two (r.index + 1) : two (r.index + 1)) + " " + name;
            return name;
        }

        void drawRowLabel (juce::Graphics& g, int y, const juce::String& t, bool on, juce::Colour c)
        {
            g.setColour (on ? c : cz::ink.withAlpha (0.25f));
            g.fillRoundedRectangle (21, (float) y - 5, 11, 11, 2);
            g.setColour (cz::ink);
            g.setFont (cz::mono (14.5f));
            g.drawText (t, 41, y - 10, 120, 20, juce::Justification::centredLeft);
        }

        void drawDisplay (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& name, float level, juce::Colour c, bool targeted)
        {
            auto rf = r.toFloat();
            g.setColour (juce::Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (rf.translated (0, 2), 9);
            g.setColour (cz::display); g.fillRoundedRectangle (rf, 9);
            g.setColour (juce::Colours::white.withAlpha (0.1f)); g.drawRoundedRectangle (rf.reduced (0.5f), 9, 1.0f);
            if (targeted) { g.setColour (c.withAlpha (0.7f)); g.drawRoundedRectangle (rf.reduced (1), 9, 1.5f); }
            const char* glyphs[] = { "<", ">", "" };
            for (int i = 0; i < 3; ++i)
            {
                auto b = juce::Rectangle<float> (rf.getX() + 10 + i * 47.0f, rf.getY() + 9, 38, rf.getHeight() - 18);
                g.setColour (juce::Colours::white.withAlpha (0.07f)); g.fillRoundedRectangle (b, 5);
                g.setColour (cz::bronze.withAlpha (0.35f)); g.drawRoundedRectangle (b, 5, 1.0f);
                g.setColour (cz::bronzeHi);
                if (i < 2) { g.setFont (cz::mono (18.0f)); g.drawText (glyphs[i], b, juce::Justification::centred); }
                else
                {   // shuffle glyph
                    const auto cc = b.getCentre();
                    juce::Path p;
                    p.startNewSubPath (cc.x - 8, cc.y - 5); p.lineTo (cc.x + 6, cc.y + 5);
                    p.startNewSubPath (cc.x - 8, cc.y + 5); p.lineTo (cc.x + 6, cc.y - 5);
                    g.strokePath (p, juce::PathStrokeType (1.8f));
                    p.clear(); p.addTriangle (cc.x + 9, cc.y - 5, cc.x + 4, cc.y - 8, cc.x + 4, cc.y - 2);
                    p.addTriangle (cc.x + 9, cc.y + 5, cc.x + 4, cc.y + 2, cc.x + 4, cc.y + 8);
                    g.fillPath (p);
                }
            }
            g.setColour (juce::Colours::white);
            g.setFont (cz::fat (27.0f));
            g.drawFittedText (name, (int) rf.getX() + 158, r.getY(), r.getWidth() - 158 - 84, r.getHeight(), juce::Justification::centredLeft, 1, 0.8f);
            // level meter (drag to set volume)
            const int bars = 10;
            for (int i = 0; i < bars; ++i)
            {
                const bool lit = (float) i < level * bars - 0.01f;
                g.setColour (lit ? c : c.withAlpha (0.22f));
                g.fillRoundedRectangle (meterRect (r).getX() + i * 6.5f, rf.getCentreY() - 9, 4.0f, 18.0f, 1.0f);
            }
        }

        juce::Rectangle<float> meterRect (juce::Rectangle<int> r) const { return { (float) r.getRight() - 78, (float) r.getY() + 8, 66, (float) r.getHeight() - 16 }; }
        juce::Rectangle<int> rowRect (int i) const { return { i % 2 == 0 ? 21 : 243, 262 + (i / 2) * 26, 206, 24 }; }

        void step (int target_, int delta)
        {
            if (target_ == 1)
            {
                const int n = (int) bassSounds().size();
                bassSound.set ((float) (((bassSound.geti() + delta) % n + n) % n));
                return;
            }
            const auto list = proc.chordSoundList();
            int cur = 0;
            const auto name = proc.currentChordSoundName();
            for (int i = 0; i < (int) list.size(); ++i)
                if (list[(size_t) i].name == name && (list[(size_t) i].user || list[(size_t) i].index == chordSound.geti())) cur = i;
            const int n = (int) list.size();
            const int next = delta == 0 ? juce::Random::getSystemRandom().nextInt (n) : ((cur + delta) % n + n) % n;
            proc.selectChordSound (list[(size_t) next]);
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            const auto pos = e.getPosition();
            for (int t = 0; t < 2; ++t)
            {
                const auto r = t == 0 ? chordRect : bassRect;
                if (! r.contains (pos)) continue;
                target = t;
                const int x = pos.x - r.getX();
                if (x >= 10 && x < 48) step (t, -1);
                else if (x >= 57 && x < 95) step (t, 1);
                else if (x >= 104 && x < 142) step (t, 0);
                else if (meterRect (r).contains (pos.toFloat())) { draggingMeter = t; setMeter (pos.x); }
                repaint();
                return;
            }
            if (juce::Rectangle<int> (16, 150, 80, 22).contains (pos)) { bassOn.set (bassOn.on() ? 0.0f : 1.0f); return; }
            const auto rs = rows();
            for (int i = 0; i < 8 && scroll + i < (int) rs.size(); ++i)
                if (rowRect (i).contains (pos))
                {
                    const auto& r = rs[(size_t) (scroll + i)];
                    if (e.mods.isPopupMenu())
                    {
                        juce::PopupMenu m;
                        const bool fav = favs.contains (r.favKey);
                        m.addItem (1, fav ? "Remove from Saved" : "Add to Saved");
                        if (r.favKey.startsWith ("u:")) m.addItem (2, "Delete user sound");
                        auto key = r.favKey;
                        m.showMenuAsync (juce::PopupMenu::Options(), [this, key, fav] (int res)
                        {
                            if (res == 1) { if (fav) favs.removeString (key); else favs.add (key); props.setValue ("favourites", favs.joinIntoString ("|")); }
                            if (res == 2)
                            {
                                const auto list = proc.chordSoundList();
                                for (auto& s : list) if (s.user && "u:" + s.name == key) proc.deleteUserSound (s.index);
                            }
                            repaint();
                        });
                        return;
                    }
                    r.select();
                    repaint();
                    return;
                }
        }
        void mouseDrag (const juce::MouseEvent& e) override { if (draggingMeter >= 0) setMeter (e.getPosition().x); }
        void mouseUp (const juce::MouseEvent&) override { draggingMeter = -1; }
        void setMeter (int x)
        {
            auto& vol = draggingMeter == 0 ? chordVol : bassVol;
            const auto m = meterRect (draggingMeter == 0 ? chordRect : bassRect);
            vol.set (juce::jlimit (0.0f, 1.0f, ((float) x - m.getX() + 3.0f) / 65.0f));
            repaint();
        }
        void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override
        {
            scroll += w.deltaY < 0 ? 2 : -2; repaint();
        }
        void setTab (int t) { tab = t; scroll = 0; repaint(); }

        CordzProcessor& proc;
        juce::PropertiesFile& props;
        P chordSound, bassSound, chordVol, bassVol, bassOn;
        TabButton stock, user, saved;
        juce::StringArray favs;
        int tab = 0, target = 0, scroll = 0, draggingMeter = -1;
        const juce::Rectangle<int> chordRect { 21, 85, 428, 52 }, bassRect { 21, 179, 428, 52 };
    };

    //==========================================================================
    // VISUALIZER
    class VisualizerPanel : public Panel
    {
    public:
        explicit VisualizerPanel (CordzProcessor& pr)
            : Panel ("VISUALIZER"), proc (pr),
              scopeBtn ("Scope", [this] { return mode == 0; }, [this] { mode = 0; repaint(); }, 14.0f),
              coresBtn ("Cores", [this] { return mode == 1; }, [this] { mode = 1; repaint(); }, 14.0f)
        {
            addAndMakeVisible (scopeBtn); addAndMakeVisible (coresBtn);
            scopeBtn.setBounds (405, 17, 78, 36); coresBtn.setBounds (488, 17, 78, 36);
        }
        void tick()
        {
            proc.copyScope (buf);
            info = proc.getChordInfo();
            phase += 0.06f;
            repaint (screen);
        }
        void paintExtra (juce::Graphics& g) override
        {
            auto s = screen.toFloat();
            g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillRoundedRectangle (s.translated (0, 3), 12);
            g.setColour (cz::display); g.fillRoundedRectangle (s, 12);
            g.saveState();
            juce::Path clip; clip.addRoundedRectangle (s, 12); g.reduceClipRegion (clip);
            g.setColour (cz::blue.withAlpha (0.07f));
            for (float x = s.getX() + 40; x < s.getRight(); x += 40) g.drawVerticalLine ((int) x, s.getY(), s.getBottom());
            for (float y = s.getY() + 40; y < s.getBottom(); y += 40) g.drawHorizontalLine ((int) y, s.getX(), s.getRight());

            if (mode == 0) drawScope (g, s.reduced (0, 70).translated (0, 10)); else drawCores (g, s.reduced (20, 80).translated (0, 15));

            // chord name + notes
            g.setColour (juce::Colours::white);
            g.setFont (cz::fat (52.0f));
            const juce::String nm = info.playing ? juce::String (info.name) : juce::String ("--");
            g.drawText (nm, (int) s.getX() + 20, (int) s.getY() + 8, 400, 60, juce::Justification::centredLeft);
            if (info.playing && ! info.roman.empty())
            {
                const float w = juce::GlyphArrangement::getStringWidth (cz::fat (52.0f), nm);
                g.setColour (cz::blueHi); g.setFont (cz::mono (18.0f));
                g.drawText (juce::String (info.roman), (int) (s.getX() + 32 + w), (int) s.getY() + 26, 80, 30, juce::Justification::centredLeft);
            }
            g.setColour (cz::blueHi);
            g.setFont (cz::mono (14.0f, false, 0.3f));
            juce::String notes;
            if (info.playing) for (size_t i = 0; i < info.notes.size(); ++i) notes << (i ? "  " : "") << noteName (info.notes[i] % 12);
            else notes = "HOLD A PAD, PLAY C3-B3";
            g.drawText (notes, (int) s.getX() + 22, (int) s.getY() + 64, 500, 20, juce::Justification::centredLeft);
            // live dots
            for (int i = 0; i < 3; ++i)
            {
                const float a = info.playing ? 0.45f + 0.55f * (0.5f + 0.5f * std::sin (phase * 2.0f - (float) i)) : 0.25f;
                g.setColour (cz::blueHi.withAlpha (a));
                g.fillEllipse (s.getRight() - 62 + i * 17.0f, s.getY() + 18, 10, 10);
            }
            // footer
            g.setColour (cz::dim);
            g.setFont (cz::mono (13.0f, false, 0.2f));
            static const char* spreads[] = { "CLOSE", "DROP 2", "OPEN" };
            juce::String foot = "VOICING " + juce::String (info.voicing + 1) + "  .  INVERSION " + juce::String (info.inversion)
                              + "  .  " + spreads[juce::jlimit (0, 2, info.spread)];
            if (info.bassNote >= 0 && info.playing) foot << "  .  BASS " << juce::String (info.bassName);
            g.drawText (foot, (int) s.getX() + 22, (int) s.getBottom() - 34, (int) s.getWidth() - 40, 20, juce::Justification::centredLeft);
            g.restoreState();
        }

        void drawScope (juce::Graphics& g, juce::Rectangle<float> r)
        {
            if (buf.size() < 1200) return;
            int start = 0;
            for (int i = 600; i > 1; --i) if (buf[(size_t) i - 1] <= 0.0f && buf[(size_t) i] > 0.0f) { start = i; break; }
            float peak = 0.02f;
            for (int i = start; i < start + 1100; ++i) peak = std::max (peak, std::abs (buf[(size_t) i]));
            gain += ((0.8f / peak) - gain) * 0.15f;
            gain = juce::jlimit (0.5f, 30.0f, gain);
            juce::Path p;
            const int len = 1100;
            for (int i = 0; i < len; i += 2)
            {
                const float x = r.getX() + r.getWidth() * (float) i / (float) len;
                const float y = r.getCentreY() - juce::jlimit (-1.0f, 1.0f, buf[(size_t) (start + i)] * gain) * r.getHeight() * 0.45f;
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setColour (cz::blueGlow.withAlpha (0.18f)); g.strokePath (p, juce::PathStrokeType (9.0f, juce::PathStrokeType::curved));
            g.setColour (cz::blueGlow.withAlpha (0.35f)); g.strokePath (p, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved));
            g.setColour (juce::Colour (0xff6fa0ff)); g.strokePath (p, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));
        }

        // Cores: one "core" (the CORDZ plug icon) per chord note, lit by the signal
        void drawCores (juce::Graphics& g, juce::Rectangle<float> r)
        {
            float rms = 0; for (int i = 0; i < 1024; ++i) rms += buf[(size_t) i] * buf[(size_t) i];
            rms = std::sqrt (rms / 1024.0f);
            level += (juce::jlimit (0.0f, 1.0f, rms * 4.0f) - level) * 0.25f;
            const int n = info.playing ? (int) info.notes.size() : 3;
            for (int i = 0; i < n; ++i)
            {
                const float t = n == 1 ? 0.5f : (float) i / (float) (n - 1);
                const int note = info.playing ? info.notes[(size_t) i] : 60 + i * 4;
                const float cx = r.getX() + r.getWidth() * (0.12f + 0.76f * t);
                const float cy = r.getCentreY() + std::sin (phase + (float) i * 1.3f) * 10.0f * level - ((float) (note % 12) - 6.0f) * 3.0f;
                const float rad = 34.0f + 10.0f * level + (float) ((note / 12) - 4) * 4.0f;
                const float a = info.playing ? 0.55f + 0.45f * level : 0.18f;
                g.setColour (cz::blueGlow.withAlpha (0.15f * a)); g.fillEllipse (cx - rad * 1.5f, cy - rad * 1.5f, rad * 3, rad * 3);
                g.setColour (cz::blue.withAlpha (a)); g.fillEllipse (cx - rad, cy - rad, rad * 2, rad * 2);
                g.setColour (cz::display); g.fillEllipse (cx - rad * 0.74f, cy - rad * 0.74f, rad * 1.48f, rad * 1.48f);
                const float dr = rad * 0.27f, rot = phase * 0.6f * (i % 2 ? -1.0f : 1.0f);
                g.setColour (cz::blue.withAlpha (a));
                for (int k = 0; k < 3; ++k)
                {
                    const float ang = rot + juce::MathConstants<float>::twoPi * (float) k / 3.0f - juce::MathConstants<float>::halfPi;
                    g.fillEllipse (cx + std::cos (ang) * rad * 0.33f - dr, cy + std::sin (ang) * rad * 0.33f - dr, dr * 2, dr * 2);
                }
                g.setColour (cz::dim.withAlpha (a));
                g.setFont (cz::mono (12.0f, false));
                g.drawText (juce::String (noteName (note % 12)) + juce::String (note / 12 - 2), (int) (cx - 30), (int) (cy + rad + 6), 60, 16, juce::Justification::centred);
            }
        }

        CordzProcessor& proc;
        BronzeButton scopeBtn, coresBtn;
        std::vector<float> buf;
        ChordInfo info;
        int mode = 0;
        float phase = 0, gain = 2, level = 0;
        const juce::Rectangle<int> screen { 22, 65, 539, 296 };
    };

    //==========================================================================
    // KEY panel: wheel + Maj/Min + key mode
    class KeyPanel : public Panel
    {
    public:
        explicit KeyPanel (CordzProcessor& pr)
            : Panel ("KEY"), key (pr.apvts, "key"), minor (pr.apvts, "key_minor"), mode (pr.apvts, "key_mode"),
              maj ("Maj", [this] { return ! minor.on(); }, [this] { minor.set (0); }),
              min ("Min", [this] { return minor.on(); }, [this] { minor.set (1); }),
              keyMode ("Key mode", [this] { return mode.on(); }, [this] { mode.set (mode.on() ? 0.0f : 1.0f); }, 14.0f)
        {
            addAndMakeVisible (maj); addAndMakeVisible (min); addAndMakeVisible (keyMode);
            maj.setBounds (290, 134, 84, 44); min.setBounds (377, 134, 84, 44); keyMode.setBounds (290, 252, 171, 32);
        }
        static constexpr float cx = 145, cy = 214, rOut = 118, rIn = 66;
        void paintExtra (juce::Graphics& g) override
        {
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillEllipse (cx - rOut - 4, cy - rOut + 4, (rOut + 4) * 2, (rOut + 6) * 2);
            // copper winding around the wheel: a cord wrapped round the key ring
            for (int t = 0; t < 120; ++t)
            {
                const float a = juce::MathConstants<float>::twoPi * (float) t / 120.0f;
                g.setColour ((t % 2 ? cz::bronzeHi : cz::bronzeLo).withAlpha (0.8f));
                g.drawLine (cx + std::sin (a) * (rOut + 2), cy - std::cos (a) * (rOut + 2), cx + std::sin (a + 0.04f) * (rOut + 7), cy - std::cos (a + 0.04f) * (rOut + 7), 2.0f);
            }
            const int sel = key.geti();
            for (int i = 0; i < 12; ++i)
            {
                const float a0 = juce::MathConstants<float>::twoPi * ((float) i - 0.5f) / 12.0f, a1 = a0 + juce::MathConstants<float>::twoPi / 12.0f;
                juce::Path seg;
                seg.addPieSegment (cx - rOut, cy - rOut, rOut * 2, rOut * 2, a0 + 0.012f, a1 - 0.012f, rIn / rOut);
                if (i == sel)
                {
                    g.setColour (cz::blueGlow.withAlpha (0.4f)); g.strokePath (seg, juce::PathStrokeType (8.0f));
                    juce::ColourGradient gr (cz::blueHi, cx, cy - rOut, cz::blue, cx, cy + rOut, false);
                    g.setGradientFill (gr);
                    g.fillPath (seg);
                }
                else
                {
                    g.setColour (juce::Colour (0xff15161a).withAlpha (0.9f)); g.fillPath (seg);
                    juce::ColourGradient gr (juce::Colours::white.withAlpha (0.12f), cx, cy - rOut, juce::Colours::white.withAlpha (0.02f), cx, cy + rOut, false);
                    g.setGradientFill (gr); g.fillPath (seg);
                    g.setColour (cz::bronze.withAlpha (0.5f)); g.strokePath (seg, juce::PathStrokeType (1.0f));
                }
                const float am = (a0 + a1) * 0.5f, rm = (rOut + rIn) * 0.5f;
                g.setColour (i == sel ? juce::Colours::white : cz::ink);
                g.setFont (cz::mono (16.0f));
                g.drawText (noteName (i), (int) (cx + std::sin (am) * rm - 20), (int) (cy - std::cos (am) * rm - 10), 40, 20, juce::Justification::centred);
            }
            g.setColour (juce::Colour (0xff07080a));
            g.fillEllipse (cx - rIn + 4, cy - rIn + 4, (rIn - 4) * 2, (rIn - 4) * 2);
            cz::drawCore (g, { cx, cy }, rIn - 12, cz::blue.withAlpha (0.13f));
            g.setColour (juce::Colours::white);
            g.setFont (cz::fat (40.0f));
            g.drawText (noteName (sel), (int) cx - 50, (int) cy - 34, 100, 46, juce::Justification::centred);
            g.setColour (cz::blueHi);
            g.setFont (cz::mono (13.0f));
            g.drawText (minor.on() ? "MINOR" : "MAJOR", (int) cx - 50, (int) cy + 12, 100, 18, juce::Justification::centred);

            g.setColour (cz::ink);
            g.setFont (cz::sans (15.0f));
            const juce::String k = juce::String (noteName (sel)) + (minor.on() ? " minor" : " major");
            g.drawFittedText (mode.on() ? "Key mode on: every key in the chord zone plays a chord that fits " + k + "."
                                        : "Key mode off: pads pick the chord. Turn it on and every key plays a chord in " + k + ".",
                              292, 186, 172, 62, juce::Justification::topLeft, 4, 0.9f);
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            const float dx = (float) e.x - cx, dy = (float) e.y - cy;
            const float d = std::sqrt (dx * dx + dy * dy);
            if (d < rIn || d > rOut) return;
            float a = std::atan2 (dx, -dy); if (a < 0) a += juce::MathConstants<float>::twoPi;
            key.set ((float) (juce::roundToInt (a / juce::MathConstants<float>::twoPi * 12.0f) % 12));
            repaint();
        }
        P key, minor, mode;
        BronzeButton maj, min, keyMode;
    };

    //==========================================================================
    // CHORD PADS
    class PadsPanel : public Panel
    {
    public:
        explicit PadsPanel (CordzProcessor& pr)
            : Panel ("CHORD PADS"), proc (pr), latch (pr.apvts, "latch"),
              latchBtn ("Latch", [this] { return latch.on(); }, [this] { latch.set (latch.on() ? 0.0f : 1.0f); if (! latch.on()) proc.uiPadMask.store (0); }, 14.0f)
        {
            addAndMakeVisible (latchBtn);
            latchBtn.setBounds (350, 16, 80, 38);
        }
        // Glass cube with the CORDZ core inside; lit = the core fills with blue light
        static void drawGlassPad (juce::Graphics& g, juce::Rectangle<float> r, bool lit)
        {
            g.setColour (juce::Colours::black.withAlpha (0.6f)); g.fillRoundedRectangle (r.translated (0, lit ? 2.0f : 6.0f), 12);
            if (lit)
                for (int k = 3; k >= 1; --k) { g.setColour (cz::blueGlow.withAlpha (0.1f * (float) k)); g.fillRoundedRectangle (r.expanded (3.0f * (float) (4 - k)), 15); }
            g.setColour (lit ? cz::blue.withAlpha (0.88f) : juce::Colour (0xff121317).withAlpha (0.92f));
            g.fillRoundedRectangle (r, 12);
            juce::ColourGradient top (juce::Colours::white.withAlpha (lit ? 0.3f : 0.12f), r.getX(), r.getY(), juce::Colours::white.withAlpha (0.0f), r.getX(), r.getCentreY(), false);
            g.setGradientFill (top); g.fillRoundedRectangle (r, 12);
            // inner bevel: the cube's far faces seen through the glass
            g.setColour (juce::Colours::white.withAlpha (lit ? 0.25f : 0.07f));
            g.drawRoundedRectangle (r.reduced (9), 7, 1.0f);
            g.drawLine (r.getX() + 3, r.getY() + 3, r.getX() + 11, r.getY() + 11, 1.0f);
            g.drawLine (r.getRight() - 3, r.getBottom() - 3, r.getRight() - 11, r.getBottom() - 11, 1.0f);
            cz::drawCore (g, r.getCentre().translated (0, 8), 21.0f, lit ? juce::Colours::white.withAlpha (0.8f) : cz::bronze.withAlpha (0.28f));
            g.setColour (lit ? juce::Colour (0xffc0d3ff) : cz::bronze.withAlpha (0.6f));
            g.drawRoundedRectangle (r.reduced (0.6f), 12, 1.2f);
        }

        juce::Rectangle<float> padRect (int i) const { return { 21.0f + (float) (i % 4) * 105.0f, 66.0f + (float) (i / 4) * 110.0f, 91, 96 }; }
        void paintExtra (juce::Graphics& g) override
        {
            const int mask = proc.padMask();
            for (int i = 0; i < NumPads; ++i)
            {
                const bool lit = (mask >> i) & 1;
                auto r = padRect (i);
                drawGlassPad (g, r, lit);
                g.setColour (lit ? juce::Colours::white : cz::ink);
                g.setFont (cz::mono (19.0f));
                g.drawText (padName (i), r.reduced (11, 9).translated (0, lit ? 1 : 0), juce::Justification::topLeft);
                g.setColour (lit ? juce::Colours::white.withAlpha (0.7f) : cz::inkSoft);
                g.setFont (cz::mono (10.0f, false));
                g.drawText (juce::String (i + 1), r.reduced (10, 8), juce::Justification::bottomRight);
            }
            g.setColour (cz::inkSoft);
            g.setFont (cz::mono (11.5f, false, 0.12f));
            g.drawFittedText (latch.on() ? "LATCH: CLICK PADS TO STICK THEM, PLAY ONE KEY.\nKEYS 1-8 ON QWERTY, OR MIDI C0-G0."
                                         : "HOLD A PAD, PLAY ONE KEY: WHOLE CHORD.\nKEYS 1-8 ON QWERTY, OR MIDI C0-G0.",
                              21, 292, 410, 40, juce::Justification::topLeft, 2, 1.0f);
        }
        void mouseDown (const juce::MouseEvent& e) override
        {
            for (int i = 0; i < NumPads; ++i)
                if (padRect (i).contains (e.position))
                {
                    const int bit = 1 << i;
                    const int m = proc.uiPadMask.load();
                    if (latch.on() || e.mods.isPopupMenu()) proc.uiPadMask.store (m ^ bit);
                    else { proc.uiPadMask.store (m | bit); held = bit; }
                    repaint();
                    return;
                }
        }
        void mouseUp (const juce::MouseEvent&) override
        {
            if (held) { proc.uiPadMask.store (proc.uiPadMask.load() & ~held); held = 0; repaint(); }
        }
        CordzProcessor& proc;
        P latch;
        BronzeButton latchBtn;
        int held = 0;
    };

    //==========================================================================
    class VoicingPanel : public Panel
    {
    public:
        explicit VoicingPanel (CordzProcessor& pr)
            : Panel ("VOICING"),
              chord (P (pr.apvts, "voicing"), "CHORD", "TURN TO RE-VOICE", true),
              bass (P (pr.apvts, "bass_oct"), "BASS", "OCTAVE", false)
        {
            addAndMakeVisible (chord); addAndMakeVisible (bass);
            chord.setBounds (32, 48, 160, 202); bass.setBounds (57, 252, 110, 124);
            chord.setTooltip ("Chord voicing: inversions, drop-2 and open spreads");
            bass.setTooltip ("Moves the bass note up or down an octave");
        }
        Knob chord, bass;
    };

    //==========================================================================
    class PerformPanel : public Panel
    {
    public:
        explicit PerformPanel (CordzProcessor& pr)
            : Panel ("PERFORM"), proc (pr),
              mode (pr.apvts, "perf_mode"), rate (pr.apvts, "perf_rate"), dir (pr.apvts, "perf_dir"),
              range (pr.apvts, "perf_range"), amount (pr.apvts, "perf_amount"), pattern (pr.apvts, "perf_pattern"), pin (pr.apvts, "perf_pin")
        {
            const char* names[] = { "Strum", "Slop", "Harp", "Arp", "Pattern" };
            for (int i = 0; i < 5; ++i)
            {
                auto* b = buttons.add (new BronzeButton (names[i], [this, i] { return mode.geti() == i + 1; },
                                                         [this, i] { mode.set (mode.geti() == i + 1 ? 0.0f : (float) (i + 1)); }, 15.0f));
                addAndMakeVisible (b); b->setBounds (19 + i * 98, 50, 96, 46);
            }
            auto add = [this] (juce::String t, std::function<bool()> lit, std::function<void()> click, juce::Rectangle<int> r)
            {
                auto* b = buttons.add (new BronzeButton (t, lit, click, 15.0f)); addAndMakeVisible (b); b->setBounds (r);
            };
            add ("1/8",  [this] { return rate.geti() == 0; }, [this] { rate.set (0); }, { 111, 104, 196, 46 });
            add ("1/16", [this] { return rate.geti() == 1; }, [this] { rate.set (1); }, { 311, 104, 196, 46 });
            add ("Up",      [this] { return dir.geti() == 0; }, [this] { dir.set (0); }, { 111, 156, 130, 46 });
            add ("Down",    [this] { return dir.geti() == 1; }, [this] { dir.set (1); }, { 244, 156, 130, 46 });
            add ("Up/Down", [this] { return dir.geti() == 2; }, [this] { dir.set (2); }, { 377, 156, 130, 46 });
            add ("1 Oct", [this] { return range.geti() == 1; }, [this] { range.set (1); }, { 111, 208, 196, 46 });
            add ("2 Oct", [this] { return range.geti() == 2; }, [this] { range.set (2); }, { 311, 208, 196, 46 });
        }
        juce::Rectangle<float> stepRect (int i) const { return { 115.0f + (float) i * 24.6f, 268.0f, 18.0f, 32.0f }; }
        juce::Rectangle<float> amountRect() const { return { 115.0f, 322.0f, 388.0f, 22.0f }; }
        void paintExtra (juce::Graphics& g) override
        {
            g.setColour (cz::ink);
            g.setFont (cz::mono (13.0f));
            g.drawText ("RATE", 21, 116, 90, 22, juce::Justification::centredLeft);
            g.drawText ("DIRECTION", 21, 168, 90, 22, juce::Justification::centredLeft);
            g.drawText ("RANGE", 21, 220, 90, 22, juce::Justification::centredLeft);
            g.drawText ("STEPS", 21, 273, 90, 22, juce::Justification::centredLeft);
            const int m = mode.geti();
            g.drawText (m == ModeStrum ? "SPEED" : m == ModeSlop ? "LOOSE" : m == ModeHarp ? "SPEED" : "AMOUNT", 21, 322, 90, 22, juce::Justification::centredLeft);

            const int mask = proc.stepMask.load();
            const int cur = proc.currentStep();
            for (int i = 0; i < 16; ++i)
            {
                auto r = stepRect (i);
                const bool on = (mask >> i) & 1;
                if (on) { g.setColour (cz::blueGlow.withAlpha (0.3f)); g.fillRoundedRectangle (r.expanded (2), 5); }
                g.setColour (on ? cz::blue : juce::Colours::white.withAlpha (0.06f));
                g.fillRoundedRectangle (r, 4);
                g.setColour (on ? juce::Colour (0xffa9c2ff) : cz::bronze.withAlpha (0.35f));
                g.drawRoundedRectangle (r.reduced (0.5f), 4, 1.0f);
                if (i == cur) { g.setColour (juce::Colours::white); g.drawRoundedRectangle (r.expanded (1.5f), 5, 2.0f); }
                if (i % 4 == 0) { g.setColour (cz::ink.withAlpha (0.5f)); g.fillRect (r.getX(), r.getBottom() + 4, r.getWidth(), 2.0f); }
            }
            // amount bar
            auto a = amountRect();
            g.setColour (juce::Colours::black.withAlpha (0.5f)); g.fillRoundedRectangle (a, 6);
            g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawRoundedRectangle (a.reduced (0.5f), 6, 1.0f);
            auto fill = a.reduced (3).withWidth ((a.getWidth() - 6) * amount.norm());
            g.setColour (cz::blue); g.fillRoundedRectangle (fill, 4);
            g.setColour (juce::Colours::white.withAlpha (0.85f)); g.setFont (cz::mono (11.0f, false));
            g.drawText (amount.text(), a.reduced (8, 0), juce::Justification::centredRight);

            // pattern selector + pin in the title row
            g.setColour (cz::ink); g.setFont (cz::mono (13.0f));
            g.drawText ("PATTERN", 250, 18, 90, 28, juce::Justification::centredRight);
            g.setColour (cz::display); g.fillRoundedRectangle (patRect().toFloat(), 6);
            g.setColour (juce::Colours::white.withAlpha (0.12f)); g.drawRoundedRectangle (patRect().toFloat().reduced (0.5f), 6, 1.0f);
            g.setColour (cz::bronzeHi); g.setFont (cz::mono (14.0f));
            g.drawText ("<", patRect().withWidth (24), juce::Justification::centred);
            g.drawText (">", patRect().withTrimmedLeft (patRect().getWidth() - 24), juce::Justification::centred);
            g.setColour (juce::Colours::white);
            g.drawText (two (pattern.geti()), patRect(), juce::Justification::centred);
            cz::drawPin (g, pinRect().toFloat(), pin.on());
        }
        juce::Rectangle<int> patRect() const { return { 348, 18, 96, 28 }; }
        juce::Rectangle<int> pinRect() const { return { 470, 14, 36, 36 }; }
        void mouseDown (const juce::MouseEvent& e) override
        {
            for (int i = 0; i < 16; ++i) if (stepRect (i).expanded (3, 4).contains (e.position)) { proc.toggleStep (i); repaint(); return; }
            if (amountRect().contains (e.position)) { draggingAmount = true; setAmount (e.position.x); return; }
            if (patRect().contains (e.getPosition()))
            {
                const int d = e.x < patRect().getCentreX() ? -1 : 1;
                pattern.set ((float) ((pattern.geti() - 1 + d + 12) % 12 + 1));
                repaint(); return;
            }
            if (pinRect().contains (e.getPosition())) { pin.set (pin.on() ? 0.0f : 1.0f); repaint(); }
        }
        void mouseDrag (const juce::MouseEvent& e) override { if (draggingAmount) setAmount (e.position.x); }
        void mouseUp (const juce::MouseEvent&) override { draggingAmount = false; }
        void setAmount (float x) { amount.set (juce::jlimit (0.0f, 1.0f, (x - amountRect().getX()) / amountRect().getWidth())); repaint(); }

        CordzProcessor& proc;
        P mode, rate, dir, range, amount, pattern, pin;
        juce::OwnedArray<BronzeButton> buttons;
        bool draggingAmount = false;
    };

    //==========================================================================
    class Fader : public juce::Component
    {
    public:
        Fader (P param, juce::String lbl) : p (param), label (std::move (lbl)) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
        juce::Rectangle<float> track() const { return { getWidth() * 0.5f - 6.0f, 16.0f, 12.0f, (float) getHeight() - 90.0f }; }
        void paint (juce::Graphics& g) override
        {
            auto t = track();
            juce::Path tube; tube.startNewSubPath (t.getCentreX(), t.getY()); tube.lineTo (t.getCentreX(), t.getBottom());
            const float y = t.getBottom() - p.norm() * t.getHeight();
            cz::drawCable (g, tube, 0.0f, 14.0f);
            if (p.norm() > 0.005f)
            {
                juce::Path lit; lit.startNewSubPath (t.getCentreX(), y); lit.lineTo (t.getCentreX(), t.getBottom());
                g.setColour (cz::blueGlow.withAlpha (0.3f)); g.strokePath (lit, juce::PathStrokeType (20.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (cz::blue); g.strokePath (lit, juce::PathStrokeType (8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (juce::Colour (0xffc8d8ff)); g.strokePath (lit, juce::PathStrokeType (2.0f));
            }
            for (int k = 0; k <= 10; ++k)
            {
                const float ty = t.getY() + t.getHeight() * (float) k / 10.0f;
                g.setColour (cz::inkSoft.withAlpha (k % 5 == 0 ? 0.6f : 0.3f));
                g.fillRect (t.getRight() + 8, ty, k % 5 == 0 ? 10.0f : 6.0f, 1.0f);
            }
            auto cap = juce::Rectangle<float> (46, 26).withCentre ({ t.getCentreX(), y });
            cz::drawBronzeBox (g, cap, 6, false);
            g.setColour (cz::blueHi); g.fillRoundedRectangle (cap.getX() + 8, cap.getCentreY() - 1.5f, cap.getWidth() - 16, 3.0f, 1.5f);
            g.setColour (cz::ink); g.setFont (cz::mono (14.0f));
            g.drawText (label, 0, getHeight() - 62, getWidth(), 20, juce::Justification::centred);
            g.setColour (cz::inkSoft); g.setFont (cz::mono (12.0f, false));
            g.drawText (p.text(), 0, getHeight() - 40, getWidth(), 18, juce::Justification::centred);
        }
        void mouseDown (const juce::MouseEvent& e) override { p.p->beginChangeGesture(); set (e.position.y); }
        void mouseDrag (const juce::MouseEvent& e) override { set (e.position.y); }
        void mouseUp (const juce::MouseEvent&) override { p.p->endChangeGesture(); }
        void mouseDoubleClick (const juce::MouseEvent&) override { p.set (p.p->convertFrom0to1 (p.p->getDefaultValue())); repaint(); }
        void set (float y) { auto t = track(); p.setNorm ((t.getBottom() - y) / t.getHeight()); repaint(); }
        P p; juce::String label;
    };

    class EffectsPanel : public Panel
    {
    public:
        explicit EffectsPanel (CordzProcessor& pr)
            : Panel ("EFFECTS"), pin (pr.apvts, "fx_pin"),
              chorus (P (pr.apvts, "chorus"), "CHORUS"), delay (P (pr.apvts, "delay"), "DELAY"), reverb (P (pr.apvts, "reverb"), "REVERB")
        {
            int x = 20;
            for (auto* f : { &chorus, &delay, &reverb }) { addAndMakeVisible (f); f->setBounds (x, 50, 90, 320); x += 92; }
        }
        void paintExtra (juce::Graphics& g) override { cz::drawPin (g, pinRect().toFloat(), pin.on()); }
        juce::Rectangle<int> pinRect() const { return { getWidth() - 52, 14, 36, 36 }; }
        void mouseDown (const juce::MouseEvent& e) override { if (pinRect().contains (e.getPosition())) { pin.set (pin.on() ? 0.0f : 1.0f); repaint(); } }
        P pin;
        Fader chorus, delay, reverb;
    };

    //==========================================================================
    // Keyboard with zone labels and roman numerals
    class Keyboard : public juce::Component
    {
    public:
        explicit Keyboard (CordzProcessor& pr) : proc (pr), keyMode (pr.apvts, "key_mode") {}
        static constexpr int lowNote = 36, highNote = 95;
        static bool isBlack (int n) { const int pc = n % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }
        float whiteW() const { return (float) getWidth() / 35.0f; }
        int whiteIndex (int n) const { static const int w[] = { 0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6 }; return ((n - lowNote) / 12) * 7 + w[n % 12]; }
        juce::Rectangle<float> keyRect (int n) const
        {
            const float ww = whiteW();
            if (! isBlack (n)) return { whiteIndex (n) * ww, 0, ww, (float) getHeight() };
            const float bw = ww * 0.58f;
            return { (whiteIndex (n) + 1) * ww - bw * 0.5f, 0, bw, getHeight() * 0.6f };
        }
        void tick()
        {
            info = proc.getChordInfo();
            repaint();
        }
        bool lit (int n) const
        {
            if (proc.keyboardState.isNoteOnForChannels (0xffff, n)) return true;
            if (info.playing && std::find (info.notes.begin(), info.notes.end(), n) != info.notes.end()) return true;
            return info.playing && n == info.bassNote;
        }
        void paint (juce::Graphics& g) override
        {
            g.setColour (juce::Colour (0xff050506)); g.fillRoundedRectangle (getLocalBounds().toFloat().expanded (6, 6), 10);
            g.setColour (juce::Colours::white.withAlpha (0.08f)); g.drawRoundedRectangle (getLocalBounds().toFloat().expanded (6, 6), 10, 1.0f);
            const auto labels = proc.keyLabels();
            const bool km = keyMode.on();
            for (int pass = 0; pass < 2; ++pass)
                for (int n = lowNote; n <= highNote; ++n)
                {
                    if (isBlack (n) != (pass == 1)) continue;
                    auto r = keyRect (n);
                    const bool on = lit (n);
                    if (pass == 0)
                    {
                        r = r.reduced (1.0f, 0).withTrimmedBottom (1);
                        if (on)
                        {
                            juce::ColourGradient gr (juce::Colour (0xff9db8ff), r.getX(), r.getY(), cz::blue, r.getX(), r.getBottom(), false);
                            g.setGradientFill (gr);
                        }
                        else
                        {
                            juce::ColourGradient gr (juce::Colour (0xffe9ebf0), r.getX(), r.getY(), juce::Colour (0xffbfc3cc), r.getX(), r.getBottom(), false);
                            g.setGradientFill (gr);
                        }
                        g.fillRoundedRectangle (r, 4);
                        if (n % 12 == 0)
                        {
                            g.setColour (on ? juce::Colours::white : juce::Colour (0xff7e838e));
                            g.setFont (cz::mono (10.5f, false));
                            g.drawText ("C" + juce::String (n / 12 - 2), r.reduced (5, 6), juce::Justification::bottomLeft);
                        }
                    }
                    else
                    {
                        g.setColour (juce::Colours::black.withAlpha (0.4f)); g.fillRoundedRectangle (r.translated (1.5f, 1.5f), 3);
                        if (on) { juce::ColourGradient gr (cz::blueHi, r.getX(), r.getY(), cz::blue.darker (0.3f), r.getX(), r.getBottom(), false); g.setGradientFill (gr); }
                        else    { juce::ColourGradient gr (juce::Colour (0xff2b2c31), r.getX(), r.getY(), juce::Colour (0xff0d0e10), r.getX(), r.getBottom(), false); g.setGradientFill (gr); }
                        g.fillRoundedRectangle (r, 3);
                    }
                    if (km && n >= CordzProcessor::chordLow && n <= CordzProcessor::chordHigh)
                    {
                        g.setColour (on ? juce::Colours::white : (isBlack (n) ? cz::blueHi : cz::blue));
                        g.setFont (cz::mono (isBlack (n) ? 10.0f : 12.0f));
                        g.drawText (juce::String (labels[(size_t) (n % 12)]), r.withTrimmedBottom (isBlack (n) ? 4 : 8).toNearestInt(), juce::Justification::centredBottom);
                    }
                }
        }
        int noteAt (juce::Point<float> p) const
        {
            for (int n = lowNote; n <= highNote; ++n) if (isBlack (n) && keyRect (n).contains (p)) return n;
            for (int n = lowNote; n <= highNote; ++n) if (! isBlack (n) && keyRect (n).contains (p)) return n;
            return -1;
        }
        void press (const juce::MouseEvent& e)
        {
            const int n = noteAt (e.position);
            if (n == current) return;
            if (current >= 0) proc.keyboardState.noteOff (1, current, 0.0f);
            current = n;
            if (n >= 0) proc.keyboardState.noteOn (1, n, juce::jlimit (0.3f, 1.0f, 0.45f + e.position.y / (float) getHeight() * 0.6f));
        }
        void mouseDown (const juce::MouseEvent& e) override { press (e); }
        void mouseDrag (const juce::MouseEvent& e) override { press (e); }
        void mouseUp (const juce::MouseEvent&) override { if (current >= 0) proc.keyboardState.noteOff (1, current, 0.0f); current = -1; }

        CordzProcessor& proc;
        P keyMode;
        ChordInfo info;
        int current = -1;
    };

    //==========================================================================
    // EDIT page panels
    class EditPanel : public Panel
    {
    public:
        EditPanel (juce::String t) : Panel (std::move (t)) {}
        Knob* knob (CordzProcessor& pr, const char* id, juce::String label, int x, int y, int w = 96)
        {
            auto* k = knobs.add (new Knob (P (pr.apvts, id), label, {}, false, true));
            addAndMakeVisible (k); k->setBounds (x, y, w, w + 44);
            return k;
        }
        void choiceRow (CordzProcessor& pr, const char* id, juce::StringArray labels, int valueOffset, int x, int y, int w)
        {
            P p (pr.apvts, id);
            for (int i = 0; i < labels.size(); ++i)
            {
                const int v = i + valueOffset;
                auto* b = buttons.add (new BronzeButton (labels[i], [p, v] { return p.geti() == v; }, [p, v] { p.set ((float) v); }, 13.5f));
                addAndMakeVisible (b); b->setBounds (x + i * (w + 4), y, w, 42);
            }
        }
        void rowLabel (juce::String t, int y) { labelsY.push_back ({ t, y }); }
        void paintExtra (juce::Graphics& g) override
        {
            g.setColour (cz::ink); g.setFont (cz::mono (13.0f));
            for (auto& l : labelsY) g.drawText (l.first, 22, l.second, 100, 42, juce::Justification::centredLeft);
        }
        juce::OwnedArray<Knob> knobs;
        juce::OwnedArray<BronzeButton> buttons;
        std::vector<std::pair<juce::String, int>> labelsY;
    };

    class SavePanel : public Panel
    {
    public:
        explicit SavePanel (CordzProcessor& pr)
            : Panel ("SAVE SOUND"), proc (pr),
              save ("Save", [] { return false; }, [this] { doSave(); }, 15.0f)
        {
            addAndMakeVisible (name);
            name.setFont (cz::sans (18.0f));
            name.setTextToShowWhenEmpty ("Sound name", cz::dim);
            name.setBounds (22, 62, 311 - 44, 40);
            name.onReturnKey = [this] { doSave(); };
            addAndMakeVisible (save);
            save.setBounds (22, 108, 120, 46);
        }
        static int getWidthHint() { return 336; }
        void doSave()
        {
            auto n = name.getText().trim();
            if (n.isEmpty()) n = proc.currentChordSoundName() + " Edit";
            status = proc.saveUserSound (n) ? "SAVED TO USER SOUNDS" : "COULD NOT SAVE";
            name.clear();
            repaint();
        }
        void paintExtra (juce::Graphics& g) override
        {
            g.setColour (cz::inkSoft); g.setFont (cz::mono (11.5f, false));
            g.drawText (status, 150, 108, 150, 46, juce::Justification::centredLeft);
            g.setColour (cz::ink); g.setFont (cz::mono (13.0f));
            g.drawFittedText ("EDITING: " + proc.currentChordSoundName().toUpperCase(), 22, 166, 267, 20, juce::Justification::centredLeft, 1);
            g.setFont (cz::mono (11.5f, false));
            g.setColour (cz::inkSoft);
            g.drawFittedText ("Saves the chord sound with its perform and effect settings. Find it under SOUND > USER. "
                              "Right-click a user sound there to delete it.", 22, 194, 267, 84, juce::Justification::topLeft, 5, 1.0f);
            g.drawFittedText ("Folder: ~/Library/Application Support/Cordz/User Sounds", 22, 290, 267, 40, juce::Justification::topLeft, 3, 1.0f);
        }
        CordzProcessor& proc;
        juce::TextEditor name;
        BronzeButton save;
        juce::String status;
    };
}

//==============================================================================
class CordzCanvas : public juce::Component
{
public:
    CordzCanvas (CordzProcessor& pr, CordzEditor& ed)
        : proc (pr), editor (ed),
          sound (pr, ed.settings()), viz (pr), key (pr), pads (pr), voicing (pr), perform (pr), effects (pr), keyboard (pr),
          osc ("OSCILLATORS"), filter ("FILTER"), amp ("AMP ENVELOPE"), bass ("BASS SOUND"), savePanel (pr),
          playTab ("PLAY", [this] { return page == 0; }, [this] { setPage (0); }),
          editTab ("EDIT", [this] { return page == 1; }, [this] { setPage (1); })
    {
        background = cz::makeBackground (CordzEditor::designW, CordzEditor::designH);
        buildCables();
        auto playing = [this] { return proc.getChordInfo().playing; };
        sound.live = playing; viz.live = playing; voicing.live = playing;
        pads.live = [this] { return proc.padMask() != 0; };
        key.live = [this] { return proc.apvts.getRawParameterValue ("key_mode")->load() > 0.5f; };
        perform.live = [this, playing] { return playing() && proc.apvts.getRawParameterValue ("perf_mode")->load() > 0.5f; };
        effects.live = [this] { return audioLevel > 0.002f; };
        wordmark = juce::ImageCache::getFromMemory (BinaryData::wordmark_png, BinaryData::wordmark_pngSize);

        sound.setBounds (35, 100, 470, 381);
        viz.setBounds (532, 100, 583, 381);
        key.setBounds (1141, 100, 480, 381);
        pads.setBounds (35, 507, 448, 381);
        voicing.setBounds (509, 507, 224, 381);
        perform.setBounds (759, 507, 527, 381);
        effects.setBounds (1312, 507, 309, 381);
        keyboard.setBounds (34, 944, 1587, 131);
        for (juce::Component* c : std::initializer_list<juce::Component*> { &sound, &viz, &key, &pads, &voicing, &perform, &effects, &keyboard })
            addAndMakeVisible (c);

        // EDIT page
        osc.setBounds (35, 100, 800, 381);
        osc.rowLabel ("OSC 1", 60); osc.rowLabel ("OSC 2", 108);
        osc.choiceRow (pr, "c_osc1", { "Sine", "Tri", "Saw", "Square", "Pulse", "Organ" }, 0, 110, 60, 86);
        osc.choiceRow (pr, "c_osc2", { "Off", "Sine", "Tri", "Saw", "Square", "Pulse", "Organ" }, 0, 110, 108, 86);
        const char* oscIds[] = { "c_unison", "c_detune", "c_osc2_level", "c_osc2_semi", "c_fm", "c_noise", "c_drive" };
        const char* oscLbl[] = { "UNISON", "DETUNE", "OSC 2", "PITCH 2", "FM", "NOISE", "DRIVE" };
        for (int i = 0; i < 7; ++i) osc.knob (pr, oscIds[i], oscLbl[i], 22 + i * 110, 176, 100);

        filter.setBounds (860, 100, 761, 381);
        filter.rowLabel ("TYPE", 60);
        filter.choiceRow (pr, "c_ftype", { "LP12", "LP24", "BP", "HP" }, 0, 110, 60, 120);
        const char* fIds[] = { "c_cutoff", "c_reso", "c_fenv", "c_fdecay" };
        const char* fLbl[] = { "CUTOFF", "RESONANCE", "ENV AMOUNT", "ENV DECAY" };
        for (int i = 0; i < 4; ++i) filter.knob (pr, fIds[i], fLbl[i], 40 + i * 180, 150, 130);

        amp.setBounds (35, 507, 690, 381);
        const char* aIds[] = { "c_attack", "c_decay", "c_sustain", "c_release", "c_width" };
        const char* aLbl[] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE", "WIDTH" };
        for (int i = 0; i < 5; ++i) amp.knob (pr, aIds[i], aLbl[i], 25 + i * 132, 120, 118);

        bass.setBounds (750, 507, 535, 381);
        const char* bIds[] = { "b_cutoff", "b_reso", "b_decay", "b_sustain", "b_glide" };
        const char* bLbl[] = { "CUTOFF", "RESO", "DECAY", "SUSTAIN", "GLIDE" };
        for (int i = 0; i < 5; ++i) bass.knob (pr, bIds[i], bLbl[i], 18 + i * 102, 130, 96);

        savePanel.setBounds (1310, 507, 311, 381);
        for (juce::Component* c : std::initializer_list<juce::Component*> { &osc, &filter, &amp, &bass, &savePanel })
            addChildComponent (c);

        addAndMakeVisible (playTab); addAndMakeVisible (editTab);
        playTab.setBounds (272, 15, 78, 42); editTab.setBounds (354, 15, 78, 42);
    }

    void setPage (int p)
    {
        page = p;
        for (juce::Component* c : std::initializer_list<juce::Component*> { &sound, &viz, &key, &pads, &voicing, &perform, &effects })
            c->setVisible (p == 0);
        for (juce::Component* c : std::initializer_list<juce::Component*> { &osc, &filter, &amp, &bass, &savePanel })
            c->setVisible (p == 1);
        repaint();
    }

    //==========================================================================
    // Cables: see-through cords that run between the panels (and behind them, visible
    // through the acrylic). They light up and carry pulses when their signal is live.
    enum LiveSource { Never = 0, ChordOn, Midi, KeyMode, Audio, BassOn, Melody, PadsHeld };
    struct Cable
    {
        juce::Path path;
        LiveSource source = Never;
        float width = 13.0f, live = 0.0f;
        bool plugEnd = false, reverse = false;
        juce::Rectangle<int> bounds;
    };
    std::vector<Cable> cables;
    float cablePhase = 0.0f;

    void addCable (juce::Path p, LiveSource src, float width, bool plugEnd, bool reverse = false)
    {
        Cable c; c.path = std::move (p); c.source = src; c.width = width; c.plugEnd = plugEnd; c.reverse = reverse;
        c.bounds = c.path.getBounds().expanded (width * 2.0f + 30.0f).getSmallestIntegerContainer();
        cables.push_back (std::move (c));
    }

    void buildCables()
    {
        auto cubic = [] (juce::Point<float> a, juce::Point<float> c1, juce::Point<float> c2, juce::Point<float> e)
        { juce::Path p; p.startNewSubPath (a); p.cubicTo (c1, c2, e); return p; };
        { // header: MIDI IN socket -> along the header edge -> plug facing the logo's plug
            juce::Path p; p.startNewSubPath (1421, 46);
            p.cubicTo (1421, 70, 1400, 70, 1370, 70); p.lineTo (330, 70);
            p.cubicTo (282, 70, 290, 49, 258, 49);
            addCable (p, Midi, 9.0f, true, true);
        }
        addCable (cubic ({ 270, 430 }, { 270, 525 }, { 823, 525 }, { 823, 430 }), ChordOn, 13.0f, false);      // sound -> visualizer
        addCable (cubic ({ 1381, 430 }, { 1381, 540 }, { 1150, 470 }, { 1150, 570 }), KeyMode, 11.0f, false);  // key -> perform
        addCable (cubic ({ 690, 610 }, { 800, 610 }, { 690, 830 }, { 800, 830 }), ChordOn, 11.0f, false);      // voicing -> perform
        { // effects -> output, down the right edge
            juce::Path p; p.startNewSubPath (1560, 720); p.cubicTo (1665, 720, 1642, 770, 1642, 820); p.lineTo (1642, 1120);
            addCable (p, Audio, 13.0f, false);
        }
        { // sound -> pads, down the left edge
            juce::Path p; p.startNewSubPath (70, 300); p.cubicTo (5, 300, 17, 350, 17, 420); p.lineTo (17, 700);
            p.cubicTo (17, 770, 5, 790, 70, 790);
            addCable (p, PadsHeld, 11.0f, false);
        }
        // zone cables feeding the keyboard
        { juce::Path p; p.startNewSubPath (621, 850); p.cubicTo (621, 930, 600, 923, 560, 923); p.lineTo (72, 923); addCable (p, BassOn, 11.0f, true); }
        { juce::Path p; p.startNewSubPath (380, 850); p.cubicTo (380, 928, 450, 923, 700, 923); p.lineTo (948, 923); addCable (p, ChordOn, 11.0f, true); }
        { juce::Path p; p.startNewSubPath (1000, 850); p.cubicTo (1000, 928, 1030, 923, 1070, 923); p.lineTo (1583, 923); addCable (p, Melody, 11.0f, true); }
    }

    float targetLive (LiveSource s, const ChordInfo& ci) const
    {
        switch (s)
        {
            case ChordOn:  return ci.playing ? 1.0f : 0.0f;
            case Midi:     return midiFlash > 0 ? 1.0f : 0.0f;
            case KeyMode:  return proc.apvts.getRawParameterValue ("key_mode")->load() > 0.5f ? 1.0f : 0.0f;
            case Audio:    return audioLevel > 0.002f ? 1.0f : 0.0f;
            case BassOn:   return ci.playing && ci.bassNote >= 0 ? 1.0f : 0.0f;
            case Melody:   for (int n = 72; n < 128; ++n) if (proc.keyboardState.isNoteOnForChannels (0xffff, n)) return 1.0f; return 0.0f;
            case PadsHeld: return proc.padMask() != 0 ? 1.0f : 0.0f;
            case Never: default: return 0.0f;
        }
    }

    void paintCable (juce::Graphics& g, const Cable& c)
    {
        std::vector<float> pulses;
        if (c.live > 0.01f)
            for (int k = 0; k < 3; ++k)
            {
                float t = std::fmod (cablePhase + (float) k / 3.0f, 1.0f);
                pulses.push_back (c.reverse ? 1.0f - t : t);
            }
        cz::drawCable (g, c.path, c.live, c.width, pulses);
        if (c.plugEnd)
        {
            const float len = c.path.getLength();
            const auto end = c.path.getPointAlongPath (len), before = c.path.getPointAlongPath (len - 6.0f);
            const float ang = std::atan2 (end.y - before.y, end.x - before.x);
            const float k = c.width / 13.0f;
            juce::Graphics::ScopedSaveState ss (g);
            g.addTransform (juce::AffineTransform::scale (k, k, end.x, end.y));
            cz::drawPlug (g, end.translated (std::cos (ang) * 22.0f, std::sin (ang) * 22.0f), ang, c.live);
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat();
        g.drawImageAt (background, 0, 0);
        // header: a dark smoked strip
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillRect (0.0f, 0.0f, b.getWidth(), 82.0f);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (0.0f, 82.0f, b.getWidth(), 1.0f);

        // logo glow + spark between the two plugs when MIDI arrives
        const float spark = cables.empty() ? 0.0f : cables[0].live;
        if (spark > 0.01f)
        {
            juce::ColourGradient rg (juce::Colours::white.withAlpha (0.9f * spark), 248, 49, cz::blueGlow.withAlpha (0.0f), 278, 49, true);
            g.setGradientFill (rg); g.fillEllipse (218, 19, 60, 60);
        }
        g.setOpacity (1.0f);
        g.drawImage (wordmark, juce::Rectangle<float> (40, 8, 200, 57), juce::RectanglePlacement::centred);

        for (auto& c : cables) paintCable (g, c);

        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (266, 10, 170, 52, 10);
        g.setColour (juce::Colours::white.withAlpha (0.1f)); g.drawRoundedRectangle (266.5f, 10.5f, 169, 51, 10, 1.0f);

        cz::drawSocket (g, { 1421, 38 }, 9.0f, midiFlash > 0);
        g.setColour (midiFlash > 0 ? cz::blueHi : cz::dim); g.setFont (cz::mono (16.0f));
        g.drawText ("MIDI IN", 1440, 22, 90, 32, juce::Justification::centredLeft);
        cz::drawBronzeBox (g, { 1527, 16, 101, 40 }, 8, false);
        g.setColour (cz::text); g.setFont (cz::mono (15.0f));
        g.drawText ("OPTIONS", 1527, 14, 101, 40, juce::Justification::centred);

        // zone labels above their cables
        g.setFont (cz::mono (11.5f));
        g.setColour (cz::bronzeHi.withAlpha (0.85f)); g.drawText ("BASS ZONE  C1-B2", 74, 897, 300, 14, juce::Justification::centredLeft);
        g.setColour (cz::blueHi);                     g.drawText ("CHORD ZONE  C3-B3", 704, 897, 300, 14, juce::Justification::centredLeft);
        g.setColour (cz::inkSoft);                    g.drawText ("MELODY  -  SINGLE NOTES", 1076, 897, 300, 14, juce::Justification::centredLeft);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (juce::Rectangle<int> (1525, 15, 105, 42).contains (e.getPosition())) showOptions();
        editor.grabKeyboardFocus();
    }

    void showOptions()
    {
        juce::PopupMenu m, size;
        m.addItem (1, "Pads on MIDI notes C0-G0", true, proc.padsOnMidi.load());
        m.addItem (2, "QWERTY keys play CORDZ (1-8 pads, A-L notes, Z/X octave)", true, editor.qwertyEnabled);
        size.addItem (10, "70%", true, scaleIs (0.7f));
        size.addItem (11, "85%", true, scaleIs (0.85f));
        size.addItem (12, "100%", true, scaleIs (1.0f));
        m.addSubMenu ("Interface size", size);
        m.addItem (3, "Reset pattern steps");
        m.addItem (4, "Open user sounds folder");
        m.addSeparator();
        m.addItem (0, "CORDZ " JucePlugin_VersionString " - original sounds, no samples", false, false);
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [this] (int r)
        {
            if (r == 1) proc.padsOnMidi.store (! proc.padsOnMidi.load());
            if (r == 2) { editor.qwertyEnabled = ! editor.qwertyEnabled; editor.settings().setValue ("qwerty", editor.qwertyEnabled); }
            if (r == 3) proc.stepMask.store (CordzProcessor::maskFromSteps (patternPreset ((int) proc.apvts.getRawParameterValue ("perf_pattern")->load() - 1)));
            if (r == 4) { CordzProcessor::userSoundFolder().createDirectory(); CordzProcessor::userSoundFolder().startAsProcess(); }
            if (r >= 10 && r <= 12) editor.setUiScale (r == 10 ? 0.7f : r == 11 ? 0.85f : 1.0f);
        });
    }
    bool scaleIs (float s) const { return std::abs ((float) editor.settings().getDoubleValue ("scale", 0.7) - s) < 0.01f; }

    void tick()
    {
        if (proc.midiActivity.exchange (false)) midiFlash = 8;
        if (midiFlash > 0) --midiFlash;
        if (page == 0) viz.tick();
        keyboard.tick();

        // cables: ease toward their live state, move the pulses, repaint only where they run
        const auto ci = proc.getChordInfo();
        { std::vector<float> sc; proc.copyScope (sc); float pk = 0; for (int i = 0; i < 512; ++i) pk = std::max (pk, std::abs (sc[(size_t) (sc.size() - 1 - (size_t) i)])); audioLevel = pk; }
        cablePhase = std::fmod (cablePhase + 0.011f, 1.0f);
        for (auto& c : cables)
        {
            const float t = targetLive (c.source, ci);
            const float before = c.live;
            c.live += (t - c.live) * (t > c.live ? 0.45f : 0.12f);
            if (c.live < 0.005f) c.live = 0.0f;
            if (c.live > 0.0f || before > 0.0f) repaint (c.bounds);
        }
        if (midiFlash > 0 || cables[0].live > 0.0f) repaint (200, 0, 1456, 82);

        // repaint the controls when anything they show has changed
        juce::int64 h = proc.padMask() * 31 + proc.currentStep() * 7 + proc.stepMask.load() * 131;
        for (auto* p : proc.getParameters())
            if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p)) h = h * 1000003 + (juce::int64) (rp->getValue() * 10000.0f);
        h += proc.currentChordSoundName().hashCode64() + (ci.playing ? 17 : 0) + (audioLevel > 0.002f ? 29 : 0);
        if (h != lastHash)
        {
            lastHash = h;
            for (juce::Component* c : std::initializer_list<juce::Component*> { &sound, &key, &pads, &voicing, &perform, &effects, &osc, &filter, &amp, &bass, &savePanel })
                if (c->isVisible()) c->repaint();
        }
    }

    CordzProcessor& proc;
    CordzEditor& editor;
    juce::Image background, wordmark;
    float audioLevel = 0.0f;
    SoundPanel sound;
    VisualizerPanel viz;
    KeyPanel key;
    PadsPanel pads;
    VoicingPanel voicing;
    PerformPanel perform;
    EffectsPanel effects;
    Keyboard keyboard;
    EditPanel osc, filter, amp, bass;
    SavePanel savePanel;
    TabButton playTab, editTab;
    int page = 0, midiFlash = 0;
    juce::int64 lastHash = 0;
};

//==============================================================================
CordzEditor::CordzEditor (CordzProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    juce::PropertiesFile::Options o;
    o.applicationName = "Cordz"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support";
    o.folderName = "Cordz";
    props = std::make_unique<juce::PropertiesFile> (o);
    qwertyEnabled = props->getBoolValue ("qwerty", true);

    setLookAndFeel (&look);
    canvas = std::make_unique<CordzCanvas> (p, *this);
    canvas->setBounds (0, 0, designW, designH);
    addAndMakeVisible (*canvas);
    setWantsKeyboardFocus (true);
    setUiScale ((float) props->getDoubleValue ("scale", 0.7));
    startTimerHz (30);
}

CordzEditor::~CordzEditor()
{
    releaseQwerty();
    setLookAndFeel (nullptr);
}

void CordzEditor::setUiScale (float s)
{
    uiScale = s;
    props->setValue ("scale", (double) s);
    canvas->setTransform (juce::AffineTransform::scale (s));
    setSize (juce::roundToInt (designW * s), juce::roundToInt (designH * s));
}

void CordzEditor::paint (juce::Graphics& g) { g.fillAll (cz::header); }
void CordzEditor::resized() {}
void CordzEditor::timerCallback() { canvas->tick(); }

// QWERTY: 1-8 hold pads; A W S E D F T G Y H U J K O L P ; play notes from C3 (chord zone); Z / X octave
static const juce::String noteKeys = "awsedftgyhujkolp;";

bool CordzEditor::keyPressed (const juce::KeyPress& k)
{
    if (! qwertyEnabled) return false;
    const auto c = (juce::juce_wchar) juce::CharacterFunctions::toLowerCase (k.getTextCharacter());
    if (c == 'z' || c == 'x')
    {
        releaseQwerty();
        qwertyBase = juce::jlimit (36, 84, qwertyBase + (c == 'z' ? -12 : 12));
        return true;
    }
    if ((c >= '1' && c <= '8') || noteKeys.containsChar (c)) return true;
    return false;
}

bool CordzEditor::keyStateChanged (bool)
{
    if (! qwertyEnabled) return false;
    bool used = false;
    int mask = proc.uiPadMask.load();
    for (int i = 0; i < 8; ++i)
    {
        const bool down = juce::KeyPress::isKeyCurrentlyDown ('1' + i);
        if (down != qwertyPads[(size_t) i])
        {
            qwertyPads[(size_t) i] = down;
            mask = down ? (mask | (1 << i)) : (mask & ~(1 << i));
            used = true;
        }
    }
    if (used) proc.uiPadMask.store (mask);
    for (int i = 0; i < noteKeys.length(); ++i)
    {
        const int note = qwertyBase + i;
        const bool down = juce::KeyPress::isKeyCurrentlyDown (noteKeys[i]) || juce::KeyPress::isKeyCurrentlyDown (juce::CharacterFunctions::toUpperCase (noteKeys[i]));
        const bool was = qwertyNotes.count (note) > 0;
        if (down && ! was) { qwertyNotes.insert (note); proc.keyboardState.noteOn (1, note, 0.8f); used = true; }
        if (! down && was) { qwertyNotes.erase (note); proc.keyboardState.noteOff (1, note, 0.0f); used = true; }
    }
    return used;
}

void CordzEditor::releaseQwerty()
{
    for (int n : qwertyNotes) proc.keyboardState.noteOff (1, n, 0.0f);
    qwertyNotes.clear();
    int mask = proc.uiPadMask.load();
    for (int i = 0; i < 8; ++i) if (qwertyPads[(size_t) i]) mask &= ~(1 << i);
    proc.uiPadMask.store (mask);
    qwertyPads.fill (false);
}
