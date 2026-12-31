#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "Engine.h"
#include "manners/MannersPresets.h"

namespace ParamIDs
{
    inline constexpr const char* engine = "engine";
    inline constexpr const char* range = "range";
    inline constexpr const char* grip = "grip";
    inline constexpr const char* follow = "follow";
    inline constexpr const char* sub1 = "sub1";
    inline constexpr const char* shape1 = "shape1";
    inline constexpr const char* sub2 = "sub2";
    inline constexpr const char* shape2 = "shape2";
    inline constexpr const char* up = "up";
    inline constexpr const char* width = "width";
    inline constexpr const char* tone = "tone";
    inline constexpr const char* bite = "bite";
    inline constexpr const char* kick = "kick";
    inline constexpr const char* dry = "dry";
    inline constexpr const char* in = "in";
    inline constexpr const char* out = "out";
    inline constexpr const char* boot = "boot";
}

class DropkickProcessor : public juce::AudioProcessor
{
public:
    DropkickProcessor();

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void reset() override { engine.reset(); }
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DROPKICK"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::UndoManager undo;                        // before apvts, which holds on to it
    juce::AudioProcessorValueTreeState apvts;
    std::unique_ptr<manners::Presets> presets;
    drop::Engine engine;

private:
    drop::Params read() const;
    std::atomic<float>* raw (const char* id) const { return apvts.getRawParameterValue (id); }
    std::atomic<float> *pEngine, *pRange, *pGrip, *pFollow, *pSub1, *pShape1, *pSub2, *pShape2, *pUp, *pWidth, *pTone, *pBite,
        *pKick, *pDry, *pIn, *pOut, *pBoot;
    std::vector<float> spare;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DropkickProcessor)
};
