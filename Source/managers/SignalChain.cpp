// managers::SignalChain: builds the effect chain, its enable toggles and the path choices.
#include "SignalChain.h"
#include "effects/Gain.h"
#include "effects/Wobble.h"
#include "effects/Distortion.h"
#include "effects/Mono.h"
#include "effects/Dropouts.h"
#include "effects/WhiteNoise.h"
#include "effects/Quality.h"
#include "effects/Limiter.h"
#include "effects/EQ.h"
#include "engine/managers/DryWetChain.h"
#include "engine/managers/PathChoiceChain.h"
#include "engine/managers/ResamplerEffectsChain.h"
#include "engine/services/ParametersTreeStateService.h"

namespace managers
{

namespace
{
std::shared_ptr<engine::managers::EffectsChainElement> makeElement (std::shared_ptr<engine::BaseProcessing> effect,
                                                                 const juce::AudioProcessorParameter* gate = nullptr)
{
    auto element = std::make_shared<engine::managers::EffectsChainElement>();
    element->effect = std::move (effect);
    element->param  = gate;
    return element;
}

// Appends an element. The id is the insert kind; the index is the current size.
void add (engine::managers::EffectsChain& chain, int id, std::shared_ptr<engine::BaseProcessing> effect,
          const juce::AudioProcessorParameter* gate = nullptr)
{
    chain.insert ((int) chain.elements.size(), id, makeElement (std::move (effect), gate));
}
} // namespace

// Builds the element tree. Element ids are the insert kinds; gates are the toggles[] entries.
//
// Tree:
//   this (top level)
//     [0]    Input Gain (Gain)
//     [0xa]  PathChoice #2, selector = "Resampler On/Off". Choice 0 -> 0xb, choice 1 -> 0xc
//              [0xb]  Global Dry/Wet (DW3), the default path
//              [0xc]  ResamplerEffectsChain, holding the same DW3 object (kind 0x11)
//     [9]    Output Gain (Gain)
//
//   DW3 (Global Dry/Wet), children in insertion order:
//     [0x12] CassetteDryWet (DW2), ungated
//              [1]  EQ ("EQ1-4"), gate toggles[4] (Enable Cassette)
//     [2]    Wobble, gate toggles[3] (Enable wow/flutter)
//     [0xd]  PathChoice #1, selector D/O = toggles[5]. Choice 0 -> 0xf (path B), choice 1 -> 0xe (path A)
//              [0xe] path A: [3] WhiteNoise (gate toggles[2]), [4] Dropouts (gate toggles[1])
//              [0xf] path B: [4] Dropouts (gate toggles[1]), [3] WhiteNoise (gate toggles[2])
//     [5]    Quality, gate toggles[4] (Enable Cassette)
//     [0x13] Distortion Dry/Wet (DW1), gate toggles[0] (Enable Distortion)
//              [6] Distortion, ungated
//     [7]    Mono, gate toggles[4] (Enable Cassette)
//     [8]    Limiter, ungated
//
// WhiteNoise and Dropouts are shared by path A and path B, in opposite order. The `created` guard in
// BaseProcessing::create stops a second registration.
void SignalChain::createChain()
{
    // Toggles are created in the order k0, k3, k4, k2, k1, k5, and stored by key.
    const char* const toggleIds[6] = {
        schmerz::ids::enableDistortion,   // k0
        schmerz::ids::enableDropouts,     // k1
        schmerz::ids::enableNoise,        // k2
        schmerz::ids::enableWowFlutter,   // k3
        schmerz::ids::enableCassette,     // k4
        schmerz::ids::dropoutsOnOff,      // k5 "D/O": path choice #1 selector
    };
    const int creationOrder[6] = { 0, 3, 4, 2, 1, 5 };
    for (int k : creationOrder)
    {
        toggles[k] = new juce::AudioParameterBool (juce::ParameterID (toggleIds[k]), toggleIds[k], true);
        treeState->addProcessorParameter (toggles[k], nullptr);
    }

    auto gain = [] (const schmerz::specs::FloatSpec& s)
    {
        auto g = std::make_shared<schmerz::effects::Gain>();
        g->paramName    = s.id;
        g->defaultValue = s.defaultValue;
        g->rangeMin     = s.min;
        g->rangeMax     = s.max;
        g->rangeSkew    = s.skew;
        return g;
    };

    auto wobble = std::make_shared<schmerz::effects::Wobble>();
    wobble->wowRateSpec     = { juce::String (schmerz::specs::wowRate.id),      schmerz::specs::wowRate.min,      schmerz::specs::wowRate.max,      schmerz::specs::wowRate.defaultValue };
    wobble->wowDepthSpec    = { juce::String (schmerz::specs::wowDepth.id),     schmerz::specs::wowDepth.min,     schmerz::specs::wowDepth.max,     schmerz::specs::wowDepth.defaultValue };
    wobble->flutterRateSpec = { juce::String (schmerz::specs::flutterRate.id),  schmerz::specs::flutterRate.min,  schmerz::specs::flutterRate.max,  schmerz::specs::flutterRate.defaultValue };
    wobble->flutterDepthSpec= { juce::String (schmerz::specs::flutterDepth.id), schmerz::specs::flutterDepth.min, schmerz::specs::flutterDepth.max, schmerz::specs::flutterDepth.defaultValue };

    auto dryWet = [] (const schmerz::specs::FloatSpec& s)
    {
        return std::make_shared<engine::managers::DryWetChain> (s.id);
    };

    // Shared leaves: one WhiteNoise and one Dropouts, inserted into both noise chains.
    auto dropouts   = std::make_shared<schmerz::effects::Dropouts>();
    auto whiteNoise = std::make_shared<schmerz::effects::WhiteNoise>();

    // Path choice #1 (selector D/O). Insert order: path A (0xe) then path B (0xf).
    auto noiseA = std::make_shared<engine::managers::EffectsChain>();
    add (*noiseA, 3, whiteNoise, toggles[2]);   // Enable Noise
    add (*noiseA, 4, dropouts,   toggles[1]);   // Enable Dropouts
    auto noiseB = std::make_shared<engine::managers::EffectsChain>();
    add (*noiseB, 4, dropouts,   toggles[1]);
    add (*noiseB, 3, whiteNoise, toggles[2]);

    auto pathChoice1 = std::make_shared<engine::managers::PathChoiceChain>();
    pathChoice1->selector = toggles[5];
    pathChoice1->addMap (0, 0xf);   // choice 0 -> path B
    pathChoice1->addMap (1, 0xe);   // choice 1 -> path A
    add (*pathChoice1, 0xe, noiseA);
    add (*pathChoice1, 0xf, noiseB);

    auto distortion = std::make_shared<schmerz::effects::Distortion>();
    auto dw1 = dryWet (schmerz::specs::dryWetDistortion);   // Distortion Dry/Wet
    add (*dw1, 6, distortion);

    auto dw2 = dryWet (schmerz::specs::dryWetCassette);     // CassetteDryWet
    add (*dw2, 1, std::make_shared<schmerz::effects::EQ>(), toggles[4]);   // Enable Cassette

    auto dw3 = dryWet (schmerz::specs::dryWetGlobal);       // Global Dry/Wet
    add (*dw3, 0x12, dw2);
    add (*dw3, 2, wobble, toggles[3]);
    add (*dw3, 0xd, pathChoice1);
    add (*dw3, 5, std::make_shared<schmerz::effects::Quality>(), toggles[4]);   // Enable Cassette
    add (*dw3, 0x13, dw1, toggles[0]);                                          // Enable Distortion
    add (*dw3, 7, std::make_shared<schmerz::effects::Mono>(), toggles[4]);      // Enable Cassette
    add (*dw3, 8, std::make_shared<schmerz::effects::Limiter>());               // see effects/Limiter.h

    // Path choice #2 (selector "Resampler On/Off"). The resampler path holds the same DW3 object.
    auto pathChoice2 = std::make_shared<engine::managers::PathChoiceChain>();
    pathChoice2->selector = resamplerToggle;
    pathChoice2->addMap (0, 0xb);   // choice 0 -> DW3
    pathChoice2->addMap (1, 0xc);   // choice 1 -> resampler
    auto resampler = std::make_shared<engine::managers::ResamplerEffectsChain>();
    add (*resampler, 0x11, dw3);
    add (*pathChoice2, 0xb, dw3);
    add (*pathChoice2, 0xc, resampler);

    add (*this, 0, gain (schmerz::specs::gainInput));
    add (*this, 0xa, pathChoice2);
    add (*this, 9, gain (schmerz::specs::gainOutput));
}

} // namespace managers
