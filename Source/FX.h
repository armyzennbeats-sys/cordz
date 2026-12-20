#pragma once
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>

namespace cordz
{
    enum FxId { Erosion = 0, Distortion, Delay, Reverb, Chorus, Phaser, NumFx };

    inline const char* fxName (int id)
    {
        static const char* n[] = { "EROSION", "DISTORTION", "DELAY", "REVERB", "CHORUS", "PHASER" };
        return n[juce::jlimit (0, NumFx - 1, id)];
    }

    struct FxParams { bool on = false; float a = 0.5f, b = 0.5f, mix = 0.3f; };

    //==========================================================================
    // Erosion: a tiny delay wobbled by band-passed noise - grit and air on the top end
    class ErosionFx
    {
    public:
        void prepare (double sr)
        {
            sampleRate = sr;
            for (auto& b : buf) b.fill (0.0f);
            for (auto& f : bp) f = {};
            pos = 0;
        }
        void process (juce::AudioBuffer<float>& io, const FxParams& p)
        {
            const float amount = p.a, freq = 200.0f * std::pow (40.0f, p.b);
            const double g = std::tan (juce::MathConstants<double>::pi * std::min ((double) freq, sampleRate * 0.45) / sampleRate);
            const double k = 1.2, a1 = 1.0 / (1.0 + g * (g + k)), a2 = g * a1, a3 = g * a2;
            for (int i = 0; i < io.getNumSamples(); ++i)
            {
                for (int ch = 0; ch < std::min (2, io.getNumChannels()); ++ch)
                {
                    auto& f = bp[(size_t) ch];
                    rng = rng * 1664525u + 1013904223u;
                    const double nz = (double) (rng >> 8) / 8388608.0 - 1.0;
                    const double v3 = nz - f.ic2, v1 = a1 * f.ic1 + a2 * v3, v2 = f.ic2 + a2 * f.ic1 + a3 * v3;
                    f.ic1 = 2 * v1 - f.ic1; f.ic2 = 2 * v2 - f.ic2;
                    const float x = io.getSample (ch, i);
                    auto& b = buf[(size_t) ch];
                    b[(size_t) pos] = x;
                    const float d = 3.0f + amount * 24.0f * (float) (0.5 + std::clamp (v1 * 3.0, -0.5, 0.5));
                    float rp = (float) pos - d;
                    while (rp < 0) rp += (float) size;
                    const int i0 = (int) rp, i1 = (i0 + 1) % size;
                    const float fr = rp - (float) i0;
                    const float y = b[(size_t) i0] * (1.0f - fr) + b[(size_t) i1] * fr;
                    io.setSample (ch, i, x + (y - x) * p.mix);
                }
                pos = (pos + 1) % size;
            }
        }
    private:
        static constexpr int size = 64;
        struct BP { double ic1 = 0, ic2 = 0; };
        std::array<std::array<float, size>, 2> buf {};
        std::array<BP, 2> bp {};
        int pos = 0;
        uint32_t rng = 9876;
        double sampleRate = 44100;
    };

    //==========================================================================
    class DistortionFx
    {
    public:
        void prepare (double sr) { sampleRate = sr; lp.fill (0.0f); }
        void process (juce::AudioBuffer<float>& io, const FxParams& p)
        {
            const float drive = 1.0f + p.a * p.a * 30.0f;
            const float norm = 1.0f / std::tanh (std::min (drive, 3.0f));
            const float tone = 1000.0f * std::pow (16.0f, p.b);
            const float coef = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * tone / (float) sampleRate);
            for (int ch = 0; ch < std::min (2, io.getNumChannels()); ++ch)
            {
                auto* d = io.getWritePointer (ch);
                for (int i = 0; i < io.getNumSamples(); ++i)
                {
                    float y = std::tanh (d[i] * drive) * norm * 0.8f;
                    lp[(size_t) ch] += coef * (y - lp[(size_t) ch]);
                    d[i] += (lp[(size_t) ch] - d[i]) * p.mix;
                }
            }
        }
    private:
        std::array<float, 2> lp {};
        double sampleRate = 44100;
    };

    //==========================================================================
    // Tempo-synced ping-pong delay
    class DelayFx
    {
    public:
        void prepare (double sr)
        {
            sampleRate = sr;
            const int n = (int) (sr * 4.0) + 8;
            for (auto& b : buf) b.assign ((size_t) n, 0.0f);
            pos = 0; damp.fill (0.0f);
        }
        void process (juce::AudioBuffer<float>& io, const FxParams& p, double bpm)
        {
            static const double divisions[] = { 0.25, 0.5, 0.75, 1.0, 1.5 }; // 1/16, 1/8, 3/16, 1/4, 3/8 (in beats)
            const int idx = juce::jlimit (0, 4, (int) std::lround (p.a * 4.0f));
            const int n = (int) buf[0].size();
            const int delay = juce::jlimit (1, n - 2, (int) (divisions[idx] * 60.0 / std::max (20.0, bpm) * sampleRate));
            const float fb = p.b * 0.85f;
            const float coef = 0.35f;
            for (int i = 0; i < io.getNumSamples(); ++i)
            {
                int rp = pos - delay; if (rp < 0) rp += n;
                const float inL = io.getSample (0, i), inR = io.getNumChannels() > 1 ? io.getSample (1, i) : inL;
                float dl = buf[0][(size_t) rp], dr = buf[1][(size_t) rp];
                damp[0] += coef * (dl - damp[0]); damp[1] += coef * (dr - damp[1]);
                buf[0][(size_t) pos] = (inL + inR) * 0.5f + damp[1] * fb; // ping-pong: L feeds from R
                buf[1][(size_t) pos] = damp[0] * fb;
                io.setSample (0, i, inL + dl * p.mix);
                if (io.getNumChannels() > 1) io.setSample (1, i, inR + dr * p.mix);
                pos = (pos + 1) % n;
            }
        }
    private:
        std::array<std::vector<float>, 2> buf;
        std::array<float, 2> damp {};
        int pos = 0;
        double sampleRate = 44100;
    };

    //==========================================================================
    class ReverbFx
    {
    public:
        void prepare (double sr) { reverb.setSampleRate (sr); reverb.reset(); }
        void process (juce::AudioBuffer<float>& io, const FxParams& p)
        {
            juce::Reverb::Parameters rp;
            rp.roomSize = 0.3f + p.a * 0.68f;
            rp.damping = p.b;
            rp.wetLevel = p.mix * 0.6f;
            rp.dryLevel = 1.0f - p.mix * 0.35f;
            rp.width = 1.0f;
            reverb.setParameters (rp);
            if (io.getNumChannels() > 1) reverb.processStereo (io.getWritePointer (0), io.getWritePointer (1), io.getNumSamples());
            else reverb.processMono (io.getWritePointer (0), io.getNumSamples());
        }
    private:
        juce::Reverb reverb;
    };

    //==========================================================================
    class ChorusFx
    {
    public:
        void prepare (const juce::dsp::ProcessSpec& spec) { chorus.prepare (spec); chorus.reset(); }
        void process (juce::AudioBuffer<float>& io, const FxParams& p)
        {
            chorus.setRate (0.1f + p.a * 3.0f);
            chorus.setDepth (0.1f + p.b * 0.6f);
            chorus.setCentreDelay (7.0f);
            chorus.setFeedback (0.0f);
            chorus.setMix (p.mix);
            juce::dsp::AudioBlock<float> block (io);
            chorus.process (juce::dsp::ProcessContextReplacing<float> (block));
        }
    private:
        juce::dsp::Chorus<float> chorus;
    };

    class PhaserFx
    {
    public:
        void prepare (const juce::dsp::ProcessSpec& spec) { phaser.prepare (spec); phaser.reset(); }
        void process (juce::AudioBuffer<float>& io, const FxParams& p)
        {
            phaser.setRate (0.05f + p.a * 2.0f);
            phaser.setDepth (0.2f + p.b * 0.8f);
            phaser.setCentreFrequency (900.0f);
            phaser.setFeedback (0.45f);
            phaser.setMix (p.mix);
            juce::dsp::AudioBlock<float> block (io);
            phaser.process (juce::dsp::ProcessContextReplacing<float> (block));
        }
    private:
        juce::dsp::Phaser<float> phaser;
    };

    //==========================================================================
    // Sidechain shapes: gain (0..1) at a position within one beat
    constexpr int numScShapes = 8;
    inline const char* scShapeName (int s)
    {
        static const char* n[] = { "CLASSIC", "SMOOTH", "TIGHT", "LONG", "PUMP", "8THS", "GATE", "BOUNCE", "DRAWN" };
        return n[juce::jlimit (0, numScShapes, s)];
    }

    inline float scShape (int shape, float ph, const std::array<float, 16>& custom)
    {
        ph = ph - std::floor (ph);
        switch (shape)
        {
            case 0: return 1.0f - std::exp (-ph * 9.0f);
            case 1: return 0.5f - 0.5f * std::cos (juce::MathConstants<float>::pi * ph);
            case 2: return ph < 0.1f ? ph / 0.1f * 0.3f : std::min (1.0f, 0.3f + (ph - 0.1f) * 7.0f);
            case 3: return std::pow (ph, 0.8f);
            case 4: { const float x = std::min (1.0f, ph / 0.65f); return x * x; }
            case 5: { const float h = ph * 2.0f - std::floor (ph * 2.0f); return 1.0f - std::exp (-h * 10.0f); }
            case 6: { const float q = ph * 4.0f - std::floor (ph * 4.0f); return q < 0.55f ? 1.0f : 0.15f; }
            case 7: { return std::min (1.0f, (1.0f - std::exp (-ph * 7.0f)) * (1.0f + 0.12f * std::sin (ph * 6.2832f * 2.0f))); }
            default:
            {
                const float x = ph * 16.0f;
                const int i0 = (int) x % 16, i1 = (i0 + 1) % 16;
                const float fr = x - std::floor (x);
                return juce::jlimit (0.0f, 1.0f, custom[(size_t) i0] * (1.0f - fr) + custom[(size_t) i1] * fr);
            }
        }
    }
}
