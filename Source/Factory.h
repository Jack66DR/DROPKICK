#pragma once

// DROPKICK's factory presets and where RANDOMISE may wander. Values are real units.

#include "manners/MannersPresets.h"
#include "PluginProcessor.h"

namespace drop
{
    inline manners::Presets::Setup presetSetup()
    {
        namespace P = ParamIDs;
        manners::Presets::Setup s;
        s.plugin = "DROPKICK";
        s.performance = juce::StringArray { P::boot };
        s.levels = juce::StringArray { P::in, P::out };

        // ENGINE: 0 divide, 1 poly. RANGE: 0 bass, 1 guitar, 2 synth.
        s.factory = {
            { "KICK OFF", {} },   // the defaults: guitar, one octave down, a bit of boot
            { "BASS PLAYER'S FRIEND", { { P::range, 0.0f }, { P::sub1, 0.75f }, { P::shape1, 0.1f }, { P::tone, 350.0f }, { P::kick, 0.25f } } },
            { "FAT LAD", { { P::range, 0.0f }, { P::sub1, 0.8f }, { P::shape1, 0.6f }, { P::sub2, 0.3f }, { P::tone, 1400.0f }, { P::kick, 0.65f }, { P::dry, 0.7f } } },
            { "BOTH BARRELS", { { P::sub1, 0.68f }, { P::shape1, 0.45f }, { P::sub2, 0.65f }, { P::shape2, 0.3f }, { P::up, 0.45f }, { P::tone, 1600.0f }, { P::kick, 0.6f }, { P::dry, 0.7f } } },
            { "PURPLE FUZZ", { { P::grip, 0.55f }, { P::sub1, 0.0f }, { P::up, 0.95f }, { P::bite, 7500.0f }, { P::kick, 0.85f }, { P::dry, 0.5f } } },
            { "DYING GOOSE", { { P::grip, 0.0f }, { P::sub1, 0.85f }, { P::shape1, 1.0f }, { P::sub2, 0.5f }, { P::shape2, 1.0f }, { P::tone, 3500.0f }, { P::kick, 0.6f }, { P::dry, 0.3f } } },
            { "ONE MAN SYNTH", { { P::grip, 0.95f }, { P::follow, 0.35f }, { P::sub1, 0.85f }, { P::shape1, 0.9f }, { P::sub2, 0.6f }, { P::shape2, 1.0f }, { P::tone, 1100.0f }, { P::kick, 0.45f }, { P::dry, 0.0f } } },
            { "CHURCH HALL ORGAN", { { P::engine, 1.0f }, { P::range, 2.0f }, { P::grip, 1.0f }, { P::follow, 0.55f }, { P::sub1, 0.7f }, { P::shape1, 0.0f }, { P::up, 0.6f }, { P::bite, 5000.0f },
                                     { P::width, 0.5f }, { P::tone, 2500.0f }, { P::kick, 0.15f }, { P::dry, 0.6f } } },
            { "TWELVE STRINGS", { { P::engine, 1.0f }, { P::grip, 1.0f }, { P::sub1, 0.0f }, { P::up, 0.6f }, { P::bite, 10000.0f }, { P::width, 0.7f }, { P::kick, 0.05f } } },
            { "CHORDS IN THE CELLAR", { { P::engine, 1.0f }, { P::range, 2.0f }, { P::grip, 0.95f }, { P::sub1, 0.75f }, { P::shape1, 0.2f }, { P::sub2, 0.45f }, { P::shape2, 0.1f }, { P::tone, 700.0f }, { P::kick, 0.35f } } },
            { "SYNTH STEROIDS", { { P::engine, 1.0f }, { P::range, 2.0f }, { P::sub1, 0.72f }, { P::shape1, 0.5f }, { P::up, 0.3f }, { P::width, 0.8f }, { P::tone, 1800.0f }, { P::kick, 0.65f }, { P::dry, 0.65f } } },
            { "WET CARDBOARD CHOIR", { { P::engine, 1.0f }, { P::range, 2.0f }, { P::grip, 0.1f }, { P::follow, 0.6f }, { P::sub1, 0.65f }, { P::sub2, 0.5f }, { P::up, 0.45f }, { P::width, 0.8f },
                                       { P::tone, 1200.0f }, { P::bite, 3000.0f }, { P::kick, 0.3f }, { P::dry, 0.2f } } },
        };

        s.randomise = {
            { P::engine, 0.0f, 1.0f }, { P::grip, 0.0f, 1.0f }, { P::follow, 0.3f, 1.0f }, { P::sub1, 0.2f, 0.9f }, { P::shape1, 0.0f, 1.0f },
            { P::sub2, 0.0f, 0.8f }, { P::shape2, 0.0f, 1.0f }, { P::up, 0.0f, 0.8f }, { P::width, 0.0f, 1.0f },
            { P::tone, 200.0f, 4000.0f }, { P::bite, 1500.0f, 12000.0f }, { P::kick, 0.0f, 0.9f }, { P::dry, 0.2f, 1.0f },
        };
        return s;
    }
}
