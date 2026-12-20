#pragma once
// CORDZ chord engine: pads + one key -> a named, voiced chord. Plain C++ (no JUCE).
#include <vector>
#include <string>
#include <array>
#include <algorithm>
#include <cmath>

namespace cordz
{
    enum Pad { PadMaj = 0, PadMin, PadSus, PadDim, Pad6, PadM7minor, PadMaj7, Pad9, NumPads };

    inline const char* padName (int p)
    {
        static const char* n[] = { "Maj", "Min", "Sus", "Dim", "6", "m7", "M7", "9" };
        return n[std::clamp (p, 0, NumPads - 1)];
    }

    inline const char* noteName (int pc)
    {
        static const char* n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return n[((pc % 12) + 12) % 12];
    }

    struct Chord
    {
        int root = 0;                 // pitch class
        std::vector<int> intervals;   // semitones above root, sorted, starting with 0
        std::string name;             // e.g. "Am7"
        std::string roman;            // in key mode, e.g. "iv"
    };

    struct Voiced
    {
        std::vector<int> notes;       // MIDI notes, sorted
        int inversion = 0, spread = 0, voicing = 0, bassNote = 36;
    };

    constexpr int numVoicingSteps = 24;

    class Theory
    {
    public:
        // pads: which of the 8 pads are held. key: pitch class of the pressed chord-zone key.
        static Chord build (const std::array<bool, NumPads>& pads, int key, bool keyMode, int keyRoot, bool minorKey)
        {
            Chord c;
            const bool anyQuality = pads[PadMaj] || pads[PadMin] || pads[PadSus] || pads[PadDim];
            int third = 4, fifth = 7;
            bool dim = false, minor = false;
            int degree = -1;

            if (keyMode)
            {
                // snap the key to the scale, then build that degree's diatonic chord
                static const int major[] = { 0, 2, 4, 5, 7, 9, 11 };
                static const int minorS[] = { 0, 2, 3, 5, 7, 8, 10 };
                const int* sc = minorKey ? minorS : major;
                int rel = ((key - keyRoot) % 12 + 12) % 12;
                degree = 0;
                for (int d = 0; d < 7; ++d) if (sc[d] <= rel) degree = d;
                c.root = (keyRoot + sc[degree]) % 12;
                auto scaleNote = [&] (int steps) { const int d = degree + steps; return sc[d % 7] + 12 * (d / 7) - sc[degree]; };
                third = scaleNote (2); fifth = scaleNote (4);
                minor = third == 3; dim = minor && fifth == 6;
                c.intervals = { 0, third, fifth };
                if (pads[PadM7minor] || pads[PadMaj7]) c.intervals.push_back (scaleNote (6));
                if (pads[Pad6]) c.intervals.push_back (scaleNote (5));
                if (pads[Pad9]) c.intervals.push_back (scaleNote (1) + 12);
            }
            if (! keyMode || anyQuality)
            {
                if (! keyMode) c.root = ((key % 12) + 12) % 12;
                // quality pads override (lets you borrow chords outside the key)
                if (pads[PadDim])      { third = 3; fifth = 6; dim = true; minor = true; }
                else if (pads[PadSus]) { third = 5; fifth = 7; minor = false; dim = false; }
                else if (pads[PadMin]) { third = 3; fifth = 7; minor = true; dim = false; }
                else if (pads[PadMaj] || ! keyMode) { third = 4; fifth = 7; minor = false; dim = false; }
                c.intervals = { 0, third, fifth };
                if (pads[Pad6])       c.intervals.push_back (9);
                if (pads[PadM7minor]) c.intervals.push_back (10);
                if (pads[PadMaj7])    c.intervals.push_back (11);
                if (pads[Pad9])       c.intervals.push_back (14);
            }
            std::sort (c.intervals.begin(), c.intervals.end());
            c.intervals.erase (std::unique (c.intervals.begin(), c.intervals.end()), c.intervals.end());
            c.name = nameFor (c.root, c.intervals);
            if (keyMode && degree >= 0) c.roman = romanFor (degree, minor, dim, minorKey, anyQuality ? (int) ((c.root - keyRoot + 12) % 12) : -1);
            return c;
        }

        // Voicing dial position 0..numVoicingSteps-1: inversion x spread x register
        static Voiced voice (const Chord& c, int voicing, int bassOctave)
        {
            Voiced v;
            const int n = (int) c.intervals.size();
            v.voicing = std::clamp (voicing, 0, numVoicingSteps - 1);
            v.inversion = v.voicing % n;
            v.spread = (v.voicing / n) % 3;
            const int registerUp = v.voicing >= numVoicingSteps / 2 ? 1 : 0;

            std::vector<int> notes;
            for (int i : c.intervals) notes.push_back (60 + c.root + i);
            std::sort (notes.begin(), notes.end());
            for (int i = 0; i < v.inversion; ++i) notes[(size_t) i] += 12;
            std::sort (notes.begin(), notes.end());
            if (v.spread == 1 && n >= 3) { notes[(size_t) (n - 2)] -= 12; }                       // drop 2
            if (v.spread == 2 && n >= 3) { for (int i = 1; i < n; i += 2) notes[(size_t) i] += 12; } // open
            std::sort (notes.begin(), notes.end());

            // keep the chord in a steady register so turning the dial re-voices instead of jumping
            const double target = 63.0 + 7.0 * registerUp;
            double mean = 0; for (int x : notes) mean += x; mean /= n;
            const int shift = (int) std::floor ((target - mean) / 12.0 + 0.5) * 12;
            for (auto& x : notes) x = std::clamp (x + shift, 24, 108);
            v.notes = notes;
            v.bassNote = std::clamp (36 + c.root + 12 * bassOctave, 24, 72);
            return v;
        }

        static std::string nameFor (int root, const std::vector<int>& iv)
        {
            auto has = [&] (int x) { return std::find (iv.begin(), iv.end(), x) != iv.end(); };
            std::string r = noteName (root);
            const bool min3 = has (3), maj3 = has (4), sus4 = has (5) && ! min3 && ! maj3, sus2 = has (2) && ! min3 && ! maj3 && ! sus4;
            const bool b5 = has (6) && ! has (7), sharp5 = has (8) && ! has (7) && maj3;
            const bool b7 = has (10), M7 = has (11), six = has (9), nine = has (14) || has (13) || has (2 + 12);
            std::string s;
            if (min3 && b5 && six && ! b7 && ! M7) return r + "dim7";
            if (min3 && b5 && b7) s = nine ? "m9b5" : "m7b5";
            else if (min3 && b5) s = "dim";
            else if (sharp5) s = "aug";
            else if (min3)
            {
                if (M7) s = nine ? "m(maj9)" : "m(maj7)";
                else if (b7) s = nine ? "m9" : "m7";
                else if (six) s = nine ? "m6/9" : "m6";
                else s = nine ? "m(add9)" : "m";
            }
            else if (sus4 || sus2)
            {
                const std::string base = sus4 ? "sus4" : "sus2";
                if (b7) s = (nine ? "9" : "7") + base;
                else if (M7) s = "maj7" + base;
                else s = base + (nine ? "add9" : "");
            }
            else
            {
                if (M7) s = nine ? "maj9" : "maj7";
                else if (b7) s = nine ? "9" : "7";
                else if (six) s = nine ? "6/9" : "6";
                else s = nine ? "add9" : "";
            }
            return r + s;
        }

        static std::string romanFor (int degree, bool minor, bool dim, bool minorKey, int borrowedRel)
        {
            static const char* up[] = { "I", "II", "III", "IV", "V", "VI", "VII" };
            static const char* lo[] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };
            (void) minorKey;
            if (borrowedRel >= 0) { std::string s = minor ? lo[degree] : up[degree]; return s + (dim ? "\xc2\xb0" : "") + "*"; }
            std::string s = minor ? lo[degree] : up[degree];
            if (dim) s += "\xc2\xb0";
            return s;
        }

        // Roman numeral labels for the 12 keys of the chord zone (empty if the key is outside the scale)
        static std::array<std::string, 12> keyLabels (int keyRoot, bool minorKey)
        {
            std::array<std::string, 12> out {};
            static const int major[] = { 0, 2, 4, 5, 7, 9, 11 };
            static const int minorS[] = { 0, 2, 3, 5, 7, 8, 10 };
            const int* sc = minorKey ? minorS : major;
            for (int d = 0; d < 7; ++d)
            {
                const int pc = (keyRoot + sc[d]) % 12;
                std::array<bool, NumPads> none {};
                auto c = build (none, pc, true, keyRoot, minorKey);
                out[(size_t) pc] = c.roman;
            }
            return out;
        }
    };
}
