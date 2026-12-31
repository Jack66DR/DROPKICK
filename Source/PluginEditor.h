#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"
#include "manners/MannersFace.h"
#include "manners/MannersMenu.h"

namespace drop::ui
{
    // The face is drawn at this size and scaled to the window.
    inline constexpr int kFaceW = 1440, kFaceH = 640;

    // A key that sets one choice parameter to one value.
    class ParamKey : public manners::Key
    {
    public:
        ParamKey (DropkickProcessor&, const juce::String& paramId, const juce::String& word, int index);
        void refresh();
    private:
        DropkickProcessor& proc;
        juce::RangedAudioParameter* param;
        int index;
    };

    // The same four cycles of your note four times over: the octave up, what you played, and the two
    // subs falling away beneath it.
    class Monitor : public juce::Component
    {
    public:
        explicit Monitor (DropkickProcessor&);
        void paint (juce::Graphics&) override;
        void tick (double t);
        void say (const juce::String&);
    private:
        DropkickProcessor& proc;
        std::array<std::array<float, drop::Scope::kPoints>, 4> wave {};
        std::array<float, 4> size {};
        float hz = 0, squash = 0;
        bool open = false, poly = false, boot = false;
        double now = 0, shownUntil = 0;
        juce::String shown;
    };
}

class DropkickEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit DropkickEditor (DropkickProcessor&);
    ~DropkickEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    // for the offline snapshot
    void pump (double dt = 1.0 / 30.0) { advance (dt); }
    void openMenu (manners::MenuCard::Page);
    void previewReadout (const juce::String& s) { monitor.say (s); }

private:
    void timerCallback() override { advance (1.0 / 30.0); }
    void advance (double dt);
    void setScale (float);
    float scale() const { return (float) getWidth() / (float) drop::ui::kFaceW; }

    DropkickProcessor& proc;
    manners::Face face;
    drop::ui::Monitor monitor { proc };
    std::vector<std::unique_ptr<manners::Dial>> dials;
    std::vector<std::unique_ptr<drop::ui::ParamKey>> keys;
    manners::Key bootKey { "BOOT", manners::Key::Style::tab };
    manners::PresetBar presetBar;
    manners::Key menuKey { "MENU", manners::Key::Style::key, manners::Icon::bars };
    manners::MenuCard menu;
    juce::String shownPreset;
    double t = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DropkickEditor)
};
