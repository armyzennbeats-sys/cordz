#pragma once
// CORDZ perform engine: turns a held chord into notes - plain, strummed, sloppy,
// harp sweeps, or tempo-synced arpeggios and rhythm patterns. Plain C++ (no JUCE).
#include <vector>
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <functional>

namespace cordz
{
    enum PerformMode { ModeOff = 0, ModeStrum, ModeSlop, ModeHarp, ModeArp, ModePattern, NumModes };
    inline const char* modeName (int m)
    {
        static const char* n[] = { "Off", "Strum", "Slop", "Harp", "Arp", "Pattern" };
        return n[std::clamp (m, 0, NumModes - 1)];
    }

    struct PerformSettings
    {
        int mode = ModeOff;
        int rate = 0;        // 0 = 1/8, 1 = 1/16
        int direction = 0;   // 0 up, 1 down, 2 up/down
        int range = 1;       // octaves, 1 or 2
        float amount = 0.4f; // strum speed / slop looseness / harp speed
        std::array<bool, 16> steps { { true, true, true, true, true, true, true, true, true, true, true, true, true, true, true, true } };
    };

    // 12 built-in rhythm patterns for Pattern mode (16 sixteenths)
    inline std::array<bool, 16> patternPreset (int i)
    {
        static const char* p[] = {
            "x...x...x...x...", "x..x..x...x..x..", "..x...x...x...x.", "x.x..x.x..x.x..x",
            "x..x...x..x...x.", "x...x.x...x.x.x.", "xx..x...xx..x...", "x.....x...x.....",
            "x..x..x.x..x..x.", "..x..x....x..x..", "x.xx.x.xx.xx.x.x", "x.......x...x.x." };
        std::array<bool, 16> s {};
        const char* str = p[((i % 12) + 12) % 12];
        for (int k = 0; k < 16; ++k) s[(size_t) k] = str[k] == 'x';
        return s;
    }

    class Performer
    {
    public:
        using Emit = std::function<void (int sampleOffset, bool on, int note, float velocity)>;

        void prepare (double sampleRate) { sr = sampleRate; reset(); }
        void reset()
        {
            events.clear(); events.reserve (512);
            sounding.fill (0);
            chord.clear(); active = false; now = 0; lastStep = -1; arpPos = 0; arpDir = 1; strumFlip = false;
        }

        bool isActive() const { return active; }
        const std::vector<int>& heldChord() const { return chord; }
        int currentStep() const { return lastStep < 0 ? -1 : (int) (lastStep % 16); }

        void chordOn (const std::vector<int>& notes, float velocity, int offset, const PerformSettings& s)
        {
            releaseAll (offset);
            cancelPendingOns();
            chord = notes;
            vel = velocity;
            active = true;
            const int64_t t0 = now + offset;
            switch (s.mode)
            {
                case ModeStrum:
                {
                    auto order = notes;
                    const bool down = s.direction == 1 || (s.direction == 2 && strumFlip);
                    if (down) std::reverse (order.begin(), order.end());
                    strumFlip = ! strumFlip;
                    const double gap = (0.004 + (1.0 - s.amount) * 0.0 + s.amount * 0.075) * sr;
                    for (size_t i = 0; i < order.size(); ++i)
                        schedule (t0 + (int64_t) (gap * (double) i), true, order[i], velocity * (1.0f - 0.04f * (float) i));
                    break;
                }
                case ModeSlop:
                    for (int n : notes)
                    {
                        const double d = rand01() * s.amount * 0.05 * sr;
                        const float v = std::clamp (velocity * (1.0f + ((float) rand01() - 0.5f) * 0.35f * s.amount), 0.05f, 1.0f);
                        schedule (t0 + (int64_t) d, true, n, v);
                    }
                    break;
                case ModeHarp:
                {
                    std::vector<int> run;
                    for (int o = 0; o < std::max (1, s.range) + 1; ++o)
                        for (int n : notes) run.push_back (n + 12 * o);
                    std::sort (run.begin(), run.end());
                    run.erase (std::unique (run.begin(), run.end()), run.end());
                    if (s.direction == 1) std::reverse (run.begin(), run.end());
                    const double gap = (0.012 + s.amount * 0.07) * sr;
                    for (size_t i = 0; i < run.size(); ++i)
                        schedule (t0 + (int64_t) (gap * (double) i), true, std::min (run[i], 108), velocity * 0.9f);
                    break;
                }
                case ModeArp:
                case ModePattern:
                    lastStep = -1;      // fire on the next grid tick, and right now:
                    arpPos = 0; arpDir = 1;
                    pendingImmediate = true;
                    immediateAt = offset;
                    break;
                case ModeOff:
                default:
                    for (int n : notes) schedule (t0, true, n, velocity);
                    break;
            }
        }

        void chordOff (int offset)
        {
            active = false;
            cancelPendingOns();
            releaseAll (offset);
            chord.clear();
        }

        // Call once per block. ppq/ppqPerSample give the musical grid for Arp and Pattern.
        void process (int numSamples, double ppqStart, double ppqPerSample, const PerformSettings& s, const Emit& emit)
        {
            const int64_t end = now + numSamples;
            if (active && (s.mode == ModeArp || s.mode == ModePattern) && ! chord.empty())
            {
                const double stepBeats = s.rate == 0 ? 0.5 : 0.25;
                const auto arpNotes = buildArp (s);
                auto fire = [&] (int at, int64_t stepIdx)
                {
                    const bool on = s.steps[(size_t) (((stepIdx % 16) + 16) % 16)];
                    const int64_t t = now + at;
                    const int64_t gate = (int64_t) (stepBeats / ppqPerSample * (s.mode == ModeArp ? 0.8 : 0.85));
                    if (! on) return;
                    if (s.mode == ModeArp)
                    {
                        if (arpNotes.empty()) return;
                        const int n = arpNotes[(size_t) (arpPos % (int) arpNotes.size())];
                        advanceArp ((int) arpNotes.size(), s.direction);
                        releaseAll (at);
                        schedule (t, true, n, vel);
                        schedule (t + gate, false, n, 0.0f);
                    }
                    else
                    {
                        releaseAll (at);
                        for (int n : chord) { schedule (t, true, n, vel); schedule (t + gate, false, n, 0.0f); }
                    }
                };
                int startI = 0;
                if (pendingImmediate)
                {
                    startI = immediateAt + 1;
                    pendingImmediate = false;
                    const int64_t stepIdx = (int64_t) std::floor ((ppqStart + immediateAt * ppqPerSample) / stepBeats);
                    lastStep = stepIdx;
                    fire (immediateAt, stepIdx);
                }
                for (int i = startI; i < numSamples; ++i)
                {
                    const int64_t stepIdx = (int64_t) std::floor ((ppqStart + i * ppqPerSample) / stepBeats);
                    if (stepIdx != lastStep)
                    {
                        lastStep = stepIdx;
                        fire (i, stepIdx);
                    }
                }
            }

            // flush scheduled events that fall in this block, in time order
            std::stable_sort (events.begin(), events.end(), [] (const Ev& a, const Ev& b) { return a.t < b.t || (a.t == b.t && ! a.on && b.on); });
            size_t k = 0;
            for (; k < events.size() && events[k].t < end; ++k)
            {
                const auto& e = events[k];
                const int off = (int) std::clamp<int64_t> (e.t - now, 0, numSamples - 1);
                if (e.on)
                {
                    if (sounding[(size_t) e.note] > 0) emit (off, false, e.note, 0.0f); // re-strike
                    else sounding[(size_t) e.note] = 1;
                    emit (off, true, e.note, e.vel);
                    sounding[(size_t) e.note] = 1;
                }
                else if (sounding[(size_t) e.note] > 0)
                {
                    sounding[(size_t) e.note] = 0;
                    emit (off, false, e.note, 0.0f);
                }
            }
            events.erase (events.begin(), events.begin() + (long) k);
            now = end;
        }

        // notes currently sounding (for the UI)
        bool isSounding (int note) const { return note >= 0 && note < 128 && sounding[(size_t) note] > 0; }

    private:
        struct Ev { int64_t t; bool on; int note; float vel; };

        void schedule (int64_t t, bool on, int note, float v)
        {
            if (note < 0 || note > 127) return;
            if (events.size() < 2000) events.push_back ({ t, on, note, v });
        }

        void releaseAll (int offset)
        {
            for (int n = 0; n < 128; ++n)
                if (sounding[(size_t) n] > 0) schedule (now + offset, false, n, 0.0f);
            // drop pending note-offs that would land later (they're covered now)
        }

        void cancelPendingOns()
        {
            events.erase (std::remove_if (events.begin(), events.end(), [] (const Ev& e) { return e.on; }), events.end());
        }

        std::vector<int> buildArp (const PerformSettings& s) const
        {
            std::vector<int> run;
            for (int o = 0; o < std::max (1, s.range); ++o)
                for (int n : chord) run.push_back (std::min (n + 12 * o, 108));
            std::sort (run.begin(), run.end());
            run.erase (std::unique (run.begin(), run.end()), run.end());
            if (s.direction == 1) std::reverse (run.begin(), run.end());
            return run;
        }

        void advanceArp (int count, int direction)
        {
            if (count <= 1) { arpPos = 0; return; }
            if (direction == 2)
            {
                arpPos += arpDir;
                if (arpPos >= count - 1) { arpPos = count - 1; arpDir = -1; }
                else if (arpPos <= 0) { arpPos = 0; arpDir = 1; }
            }
            else arpPos = (arpPos + 1) % count;
        }

        double rand01()
        {
            rng = rng * 1664525u + 1013904223u;
            return (double) (rng >> 8) / 16777216.0;
        }

        double sr = 44100;
        std::vector<Ev> events;
        std::array<uint8_t, 128> sounding {};
        std::vector<int> chord;
        

        float vel = 0.8f;
        bool active = false, strumFlip = false, pendingImmediate = false;
        int immediateAt = 0;
        int64_t now = 0, lastStep = -1;
        int arpPos = 0, arpDir = 1;
        uint32_t rng = 777;
    };
}
