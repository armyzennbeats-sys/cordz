#pragma once
#include <string>
#include <vector>
#include <array>
#include "Perform.h"

namespace cordz
{
    enum Wave { Off = 0, Sine, Triangle, Saw, Square, Pulse, Organ };
    enum FilterType { LP12 = 0, LP24, BP, HP };

    struct Engine
    {
        int   osc1 = Saw;       float osc1Level = 1.0f;
        int   unison = 1;       float uniDetune = 0.0f;
        float pulseWidth = 0.5f;
        int   osc2 = Off;       float osc2Level = 0.0f;
        float osc2Semi = 0.0f;  float osc2Detune = 0.0f;
        float sub = 0.0f;       float noise = 0.0f;
        float fmRatio = 0.0f;   float fmIndex = 0.0f;     float fmEnv = 0.0f;
        float organ[4] = { 0, 0, 0, 0 };
        int   filterType = LP24;
        float filterEnv = 0.0f, filterDecay = 0.25f, keytrack = 0.3f, drive = 0.0f, velToFilter = 0.3f;
        float pitchEnv = 0.0f, pitchDecay = 0.03f;
        float gain = 1.0f;
    };

    struct Shape
    {
        float cutoff = 2000.0f, reso = 0.15f, contour = 1.0f;
        float attack = 0.003f, decay = 0.5f, sustain = 0.7f, release = 0.3f, curve = 0.0f;
        float glide = 40.0f, width = 0.5f;
        bool  mono = false, legato = true;
    };

    struct FxAmounts { float chorus = 0.2f, delay = 0.15f, reverb = 0.3f; };

    struct Sound
    {
        std::string name;
        Engine engine;
        Shape shape;
        bool hasPerform = false;
        PerformSettings perform;
        FxAmounts fx;
        bool user = false;
    };

    const std::vector<Sound>& chordSounds();
    const std::vector<Sound>& bassSounds();
}
