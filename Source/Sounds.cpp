// CORDZ factory sounds: all original, made with CORDZ's own synth engine.
#include "Sounds.h"
#include <functional>

namespace cordz
{
namespace
{
    Sound S (const char* name, const std::function<void (Engine&, Shape&)>& f, FxAmounts fx = {})
    {
        Sound s; s.name = name; f (s.engine, s.shape); s.fx = fx; return s;
    }
    Sound withPerform (Sound s, int mode, int rate = 0, int dir = 0, int range = 1, float amount = 0.4f, int pattern = -1)
    {
        s.hasPerform = true;
        s.perform.mode = mode; s.perform.rate = rate; s.perform.direction = dir; s.perform.range = range; s.perform.amount = amount;
        if (pattern >= 0) s.perform.steps = patternPreset (pattern);
        return s;
    }

    std::vector<Sound> buildChords()
    {
        std::vector<Sound> v;
        // 01-08: the sounds from the CORDZ mock-ups
        v.push_back (S ("Dead Battery", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 0.35f; e.fmEnv = 1.6f; e.filterDecay = 0.4f; e.osc2 = Triangle; e.osc2Level = 0.25f; e.osc2Semi = 12; e.filterType = LP12;
                                                                  s.cutoff = 5000; s.decay = 1.6f; s.sustain = 0.35f; s.release = 0.5f; }, { 0.35f, 0.1f, 0.25f }));
        v.push_back (withPerform (S ("Jumper Cables", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.4f; e.osc2Detune = 7; e.filterEnv = 2.2f; e.filterDecay = 0.25f;
                                                                  s.cutoff = 700; s.reso = 0.25f; s.decay = 0.8f; s.sustain = 0.2f; s.release = 0.4f; }, { 0.2f, 0.2f, 0.3f }), ModeStrum, 0, 0, 1, 0.35f));
        v.push_back (withPerform (S ("Live Wire", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.unison = 3; e.uniDetune = 14; e.filterEnv = 2.5f; e.filterDecay = 0.18f; e.velToFilter = 0.6f;
                                                                  s.cutoff = 900; s.reso = 0.3f; s.decay = 0.35f; s.sustain = 0.15f; s.release = 0.3f; s.width = 0.7f; }, { 0.25f, 0.35f, 0.3f }), ModeArp, 0, 0, 2, 0.4f));
        v.push_back (withPerform (S ("Copper Rain", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.fmRatio = 3.5f; e.fmIndex = 0.3f; e.fmEnv = 2.2f; e.filterDecay = 0.2f; e.filterType = LP12;
                                                                  s.cutoff = 7000; s.decay = 0.9f; s.sustain = 0.0f; s.release = 0.8f; }, { 0.15f, 0.4f, 0.45f }), ModeArp, 1, 1, 2, 0.4f));
        v.push_back (S ("Fuse Box", [] (Engine& e, Shape& s) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.7f; e.organ[2] = 0.4f; e.organ[3] = 0.25f; e.filterType = LP12; e.drive = 0.2f;
                                                                  s.cutoff = 4000; s.attack = 0.005f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.12f; }, { 0.45f, 0.0f, 0.25f }));
        v.push_back (S ("Night Bus", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.unison = 4; e.uniDetune = 16; e.osc2 = Triangle; e.osc2Level = 0.3f; e.osc2Semi = -12;
                                                                  s.cutoff = 1600; s.reso = 0.1f; s.attack = 0.5f; s.decay = 1.5f; s.sustain = 0.8f; s.release = 1.4f; s.width = 0.8f; }, { 0.3f, 0.2f, 0.55f }));
        v.push_back (withPerform (S ("Static Choir", [] (Engine& e, Shape& s) { e.osc1 = Triangle; e.unison = 5; e.uniDetune = 10; e.noise = 0.04f; e.filterType = BP;
                                                                  s.cutoff = 1200; s.reso = 0.35f; s.attack = 0.25f; s.decay = 1.0f; s.sustain = 0.85f; s.release = 1.0f; s.width = 0.75f; }, { 0.4f, 0.1f, 0.6f }), ModeSlop, 0, 0, 1, 0.6f));
        v.push_back (withPerform (S ("Grid Hum", [] (Engine& e, Shape& s) { e.osc1 = Square; e.osc2 = Saw; e.osc2Level = 0.5f; e.osc2Detune = -8; e.filterEnv = 1.5f; e.filterDecay = 0.12f;
                                                                  s.cutoff = 800; s.reso = 0.2f; s.decay = 0.25f; s.sustain = 0.3f; s.release = 0.15f; }, { 0.1f, 0.25f, 0.2f }), ModePattern, 1, 0, 1, 0.4f, 1));
        // 09-32
        v.push_back (S ("Glass Outlet", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 0.5f; e.fmEnv = 1.2f; e.filterDecay = 0.3f; e.filterType = LP12;
                                                                  s.cutoff = 8000; s.decay = 1.2f; s.sustain = 0.3f; s.release = 0.9f; }, { 0.2f, 0.25f, 0.5f }));
        v.push_back (S ("Velvet Current", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.unison = 3; e.uniDetune = 9; e.filterEnv = 0.6f; e.filterDecay = 0.8f;
                                                                  s.cutoff = 1100; s.attack = 0.15f; s.decay = 1.2f; s.sustain = 0.75f; s.release = 0.9f; s.width = 0.7f; }, { 0.35f, 0.15f, 0.45f }));
        v.push_back (withPerform (S ("Short Circuit", [] (Engine& e, Shape& s) { e.osc1 = Pulse; e.pulseWidth = 0.3f; e.filterEnv = 3.0f; e.filterDecay = 0.08f;
                                                                  s.cutoff = 600; s.reso = 0.35f; s.decay = 0.15f; s.sustain = 0.0f; s.release = 0.1f; }, { 0.0f, 0.4f, 0.25f }), ModeArp, 1, 0, 2, 0.4f));
        v.push_back (withPerform (S ("Neon Tube", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.6f; e.osc2Semi = 12; e.osc2Detune = 5; e.filterEnv = 2.0f; e.filterDecay = 0.2f;
                                                                  s.cutoff = 1200; s.reso = 0.2f; s.decay = 0.4f; s.sustain = 0.2f; s.release = 0.35f; }, { 0.25f, 0.3f, 0.35f }), ModeArp, 0, 2, 2, 0.4f));
        v.push_back (S ("Soft Static", [] (Engine& e, Shape& s) { e.osc1 = Triangle; e.osc2 = Sine; e.osc2Level = 0.5f; e.osc2Semi = 12; e.noise = 0.03f;
                                                                  s.cutoff = 3000; s.attack = 0.08f; s.decay = 1.0f; s.sustain = 0.6f; s.release = 0.7f; }, { 0.3f, 0.1f, 0.4f }));
        v.push_back (S ("Power Line", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.unison = 5; e.uniDetune = 22; e.drive = 0.25f;
                                                                  s.cutoff = 3500; s.reso = 0.1f; s.attack = 0.01f; s.decay = 1.0f; s.sustain = 0.85f; s.release = 0.4f; s.width = 0.9f; }, { 0.15f, 0.2f, 0.35f }));
        v.push_back (withPerform (S ("Spark Plug", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.filterEnv = 3.0f; e.filterDecay = 0.1f; e.drive = 0.3f;
                                                                  s.cutoff = 500; s.reso = 0.4f; s.decay = 0.2f; s.sustain = 0.0f; s.release = 0.12f; }, { 0.1f, 0.3f, 0.2f }), ModePattern, 1, 0, 1, 0.4f, 3));
        v.push_back (S ("Amber Bulb", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 0.2f; e.fmEnv = 0.8f; e.filterDecay = 0.6f; e.osc2 = Sine; e.osc2Level = 0.3f; e.osc2Semi = 19; e.filterType = LP12;
                                                                  s.cutoff = 4500; s.decay = 2.0f; s.sustain = 0.45f; s.release = 0.8f; }, { 0.4f, 0.15f, 0.35f }));
        v.push_back (S ("Tape Hiss Keys", [] (Engine& e, Shape& s) { e.osc1 = Triangle; e.osc2 = Square; e.osc2Level = 0.15f; e.noise = 0.05f; e.drive = 0.35f; e.filterEnv = 0.8f; e.filterDecay = 0.4f;
                                                                  s.cutoff = 1800; s.decay = 1.4f; s.sustain = 0.4f; s.release = 0.5f; }, { 0.55f, 0.1f, 0.3f }));
        v.push_back (S ("Old Radio", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.filterType = BP; e.drive = 0.4f; e.noise = 0.04f;
                                                                  s.cutoff = 1400; s.reso = 0.4f; s.attack = 0.01f; s.decay = 1.0f; s.sustain = 0.7f; s.release = 0.3f; }, { 0.2f, 0.3f, 0.25f }));
        v.push_back (S ("Cathode Choir", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.unison = 6; e.uniDetune = 12; e.filterType = BP;
                                                                  s.cutoff = 900; s.reso = 0.3f; s.attack = 0.6f; s.decay = 1.5f; s.sustain = 0.9f; s.release = 1.6f; s.width = 0.85f; }, { 0.35f, 0.1f, 0.7f }));
        v.push_back (S ("Brown Out", [] (Engine& e, Shape& s) { e.osc1 = Square; e.unison = 2; e.uniDetune = 8; e.filterEnv = 1.0f; e.filterDecay = 0.5f; e.drive = 0.3f;
                                                                  s.cutoff = 500; s.reso = 0.2f; s.attack = 0.02f; s.decay = 1.0f; s.sustain = 0.6f; s.release = 0.5f; }, { 0.3f, 0.2f, 0.3f }));
        v.push_back (withPerform (S ("Solder Pad", [] (Engine& e, Shape& s) { e.osc1 = Triangle; e.unison = 3; e.uniDetune = 8; e.osc2 = Sine; e.osc2Level = 0.4f; e.osc2Semi = 12;
                                                                  s.cutoff = 2500; s.attack = 0.4f; s.decay = 1.0f; s.sustain = 0.8f; s.release = 1.2f; s.width = 0.7f; }, { 0.3f, 0.3f, 0.55f }), ModeArp, 0, 0, 1, 0.4f));
        v.push_back (S ("Signal Bloom", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.unison = 3; e.uniDetune = 11; e.filterEnv = 1.5f; e.filterDecay = 1.2f;
                                                                  s.cutoff = 400; s.reso = 0.25f; s.attack = 0.3f; s.decay = 2.0f; s.sustain = 0.7f; s.release = 1.0f; s.width = 0.7f; }, { 0.25f, 0.2f, 0.5f }));
        v.push_back (withPerform (S ("Wire Harp", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.fmRatio = 2.0f; e.fmIndex = 0.4f; e.fmEnv = 2.5f; e.filterDecay = 0.12f; e.filterType = LP12;
                                                                  s.cutoff = 6000; s.decay = 1.0f; s.sustain = 0.0f; s.release = 1.0f; }, { 0.15f, 0.2f, 0.55f }), ModeHarp, 0, 0, 2, 0.3f));
        v.push_back (S ("Phase Lamp", [] (Engine& e, Shape& s) { e.osc1 = Pulse; e.pulseWidth = 0.4f; e.unison = 2; e.uniDetune = 6; e.filterEnv = 0.8f; e.filterDecay = 0.6f;
                                                                  s.cutoff = 1300; s.reso = 0.2f; s.attack = 0.05f; s.decay = 1.2f; s.sustain = 0.6f; s.release = 0.6f; }, { 0.6f, 0.15f, 0.35f }));
        v.push_back (S ("Rust Organ", [] (Engine& e, Shape& s) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.4f; e.organ[2] = 0.6f; e.noise = 0.02f; e.drive = 0.45f; e.filterType = LP12;
                                                                  s.cutoff = 3000; s.attack = 0.004f; s.decay = 1.0f; s.sustain = 0.9f; s.release = 0.1f; }, { 0.5f, 0.0f, 0.2f }));
        v.push_back (S ("Transformer", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.7f; e.osc2Semi = 7; e.unison = 2; e.uniDetune = 10; e.drive = 0.3f;
                                                                  s.cutoff = 2200; s.reso = 0.2f; s.decay = 1.0f; s.sustain = 0.8f; s.release = 0.4f; }, { 0.2f, 0.25f, 0.3f }));
        v.push_back (S ("Coil Bell", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.fmRatio = 3.5f; e.fmIndex = 0.6f; e.fmEnv = 1.5f; e.filterDecay = 0.4f; e.filterType = LP12;
                                                                  s.cutoff = 9000; s.decay = 2.2f; s.sustain = 0.0f; s.release = 1.5f; }, { 0.2f, 0.35f, 0.6f }));
        v.push_back (withPerform (S ("Night Shift", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 0.3f; e.fmEnv = 1.2f; e.filterDecay = 0.3f; e.filterType = LP12;
                                                                  s.cutoff = 4500; s.decay = 0.8f; s.sustain = 0.2f; s.release = 0.4f; }, { 0.3f, 0.3f, 0.35f }), ModePattern, 1, 0, 1, 0.4f, 6));
        v.push_back (S ("Voltage Drift", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.unison = 4; e.uniDetune = 28; e.filterEnv = 0.4f; e.filterDecay = 2.0f;
                                                                  s.cutoff = 900; s.attack = 0.9f; s.decay = 2.5f; s.sustain = 0.8f; s.release = 2.0f; s.width = 1.0f; }, { 0.4f, 0.25f, 0.75f }));
        v.push_back (withPerform (S ("Dim Switch", [] (Engine& e, Shape& s) { e.osc1 = Triangle; e.osc2 = Square; e.osc2Level = 0.2f; e.osc2Semi = 12; e.filterEnv = 1.2f; e.filterDecay = 0.1f;
                                                                  s.cutoff = 1500; s.decay = 0.5f; s.sustain = 0.1f; s.release = 0.3f; }, { 0.15f, 0.2f, 0.3f }), ModeStrum, 0, 2, 1, 0.6f));
        v.push_back (S ("Breaker Pad", [] (Engine& e, Shape& s) { e.osc1 = Square; e.unison = 4; e.uniDetune = 12; e.filterEnv = 0.5f; e.filterDecay = 1.0f;
                                                                  s.cutoff = 1000; s.reso = 0.15f; s.attack = 0.35f; s.decay = 1.5f; s.sustain = 0.8f; s.release = 1.2f; s.width = 0.8f; }, { 0.35f, 0.2f, 0.6f }));
        v.push_back (S ("Ground Loop", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.sub = 0.3f; e.filterEnv = 1.8f; e.filterDecay = 0.3f; e.drive = 0.2f;
                                                                  s.cutoff = 650; s.reso = 0.3f; s.decay = 0.6f; s.sustain = 0.4f; s.release = 0.35f; }, { 0.2f, 0.25f, 0.3f }));
        static const float levels[] = { 0.551f, 0.771f, 1.006f, 0.765f, 0.451f, 0.699f, 1.741f, 0.980f, 0.463f, 0.707f, 0.923f, 0.682f, 0.502f, 0.505f, 0.805f, 0.433f, 0.488f, 0.742f, 1.020f, 0.531f, 0.554f, 0.765f, 0.647f, 0.612f, 0.378f, 0.456f, 0.512f, 0.833f, 0.867f, 0.928f, 0.543f, 0.673f };  // measured level matching (4-note chord)
        for (size_t i = 0; i < v.size() && i < sizeof (levels) / sizeof (levels[0]); ++i) v[i].engine.gain *= levels[i];
        return v;
    }

    std::vector<Sound> buildBass()
    {
        std::vector<Sound> v;
        auto B = [] (const char* n, const std::function<void (Engine&, Shape&)>& f) { Sound s = S (n, [f] (Engine& e, Shape& sh) { sh.mono = true; sh.release = 0.1f; f (e, sh); }, { 0, 0, 0 }); return s; };
        v.push_back (B ("Battery Sub", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.osc2 = Triangle; e.osc2Level = 0.3f; e.drive = 0.15f; e.filterType = LP12; s.cutoff = 2000; s.decay = 1.0f; s.sustain = 0.9f; }));
        v.push_back (B ("Low Hum", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.sub = 0.7f; e.filterEnv = 1.0f; e.filterDecay = 0.35f; s.cutoff = 350; s.reso = 0.15f; s.decay = 0.8f; s.sustain = 0.8f; }));
        v.push_back (B ("Live Bass", [] (Engine& e, Shape& s) { e.osc1 = Square; e.sub = 0.5f; e.filterEnv = 2.0f; e.filterDecay = 0.15f; s.cutoff = 400; s.reso = 0.25f; s.decay = 0.4f; s.sustain = 0.5f; }));
        v.push_back (B ("Copper Pluck", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.sub = 0.6f; e.filterEnv = 3.0f; e.filterDecay = 0.1f; s.cutoff = 260; s.reso = 0.3f; s.decay = 0.25f; s.sustain = 0.0f; s.curve = 0.4f; }));
        v.push_back (B ("Fuse Bass", [] (Engine& e, Shape& s) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[1] = 0.6f; e.organ[2] = 0.3f; e.sub = 0.7f; e.filterType = LP12; s.cutoff = 3000; s.decay = 0.5f; s.sustain = 0.6f; }));
        v.push_back (B ("Night Bass", [] (Engine& e, Shape& s) { e.osc1 = Triangle; e.sub = 0.8f; e.filterEnv = 0.8f; e.filterDecay = 0.3f; s.cutoff = 700; s.decay = 1.0f; s.sustain = 0.85f; s.glide = 80; }));
        v.push_back (B ("Grid Sub", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.pitchEnv = 4; e.pitchDecay = 0.02f; e.drive = 0.3f; e.filterType = LP12; s.cutoff = 3000; s.decay = 0.9f; s.sustain = 0.7f; }));
        v.push_back (B ("Reese Cable", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.unison = 2; e.uniDetune = 18; e.sub = 0.5f; s.cutoff = 700; s.reso = 0.15f; s.decay = 1.0f; s.sustain = 0.9f; s.width = 0.6f; }));
        v.push_back (B ("Fifth Wire", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.osc2 = Saw; e.osc2Level = 0.6f; e.osc2Semi = 7; e.sub = 0.6f; e.filterEnv = 1.5f; e.filterDecay = 0.2f; s.cutoff = 450; s.reso = 0.2f; s.decay = 0.5f; s.sustain = 0.5f; }));
        v.push_back (B ("808 Plug", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.pitchEnv = 12; e.pitchDecay = 0.035f; e.drive = 0.4f; e.filterType = LP12; e.keytrack = 0.0f; s.cutoff = 6000; s.decay = 1.4f; s.sustain = 0.5f; s.release = 0.3f; s.glide = 90; }));
        v.push_back (B ("Organ Ground", [] (Engine& e, Shape& s) { e.osc1 = Organ; e.organ[0] = 1.0f; e.organ[2] = 0.5f; e.sub = 0.6f; e.filterType = LP12; s.cutoff = 2000; s.decay = 0.6f; s.sustain = 0.4f; }));
        v.push_back (B ("Acid Lead", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.filterEnv = 3.0f; e.filterDecay = 0.2f; e.velToFilter = 0.8f; e.drive = 0.35f; s.cutoff = 300; s.reso = 0.7f; s.decay = 0.3f; s.sustain = 0.4f; s.glide = 60; }));
        v.push_back (B ("Rubber Band", [] (Engine& e, Shape& s) { e.osc1 = Sine; e.fmRatio = 1.0f; e.fmIndex = 0.8f; e.fmEnv = 1.5f; e.filterDecay = 0.1f; e.pitchEnv = 2; e.pitchDecay = 0.02f; e.filterType = LP12; s.cutoff = 3000; s.decay = 0.35f; s.sustain = 0.25f; }));
        v.push_back (B ("Deep Current", [] (Engine& e, Shape& s) { e.osc1 = Saw; e.osc2 = Square; e.osc2Level = 0.5f; e.osc2Detune = 6; e.sub = 0.6f; e.filterEnv = 0.8f; e.filterDecay = 0.6f; s.cutoff = 300; s.reso = 0.3f; s.decay = 1.0f; s.sustain = 0.85f; s.glide = 70; }));
        static const float levels[] = { 0.857f, 1.045f, 1.359f, 2.941f, 1.358f, 0.867f, 0.972f, 1.302f, 1.378f, 1.002f, 1.867f, 1.426f, 2.850f, 1.096f };  // measured level matching
        for (size_t i = 0; i < v.size() && i < sizeof (levels) / sizeof (levels[0]); ++i) v[i].engine.gain *= levels[i];
        return v;
    }
}

const std::vector<Sound>& chordSounds() { static const std::vector<Sound> v = buildChords(); return v; }
const std::vector<Sound>& bassSounds()  { static const std::vector<Sound> v = buildBass();   return v; }
}
