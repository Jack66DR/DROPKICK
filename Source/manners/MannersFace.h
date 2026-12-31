#pragma once

// manners! DSP shared case
// ------------------------
// One case for every plugin in the family: walnut cheeks, brushed steel strips, a cream paper header,
// dark olive panels with cream title bands, teal CRT glass, silver-capped knobs on knurled rings and amber
// lit keys. A plugin builds its editor from a Face: it adds panels and glass, then lays controls on top.
//
// Drop the whole Source/manners folder into a plugin and add Resources/Inter-*.ttf and
// Resources/ShareTechMono-Regular.ttf to its binary data (names InterRegular_ttf, InterSemiBold_ttf,
// InterBold_ttf, ShareTechMonoRegular_ttf).

#include <juce_audio_processors/juce_audio_processors.h>

namespace manners
{
    //==========================================================================
    namespace col
    {
        // The case has two palettes, light (cream paper, the original) and dark (the same case after
        // dusk). These are variables, not constants: setMode() swaps them, once, before the editor is built.
        // The glass, the phosphors and the amber keys are the same in both.
        inline juce::Colour glass  { 0xff0b1815 };
        inline juce::Colour teal   { 0xff5ce6d4 };
        inline juce::Colour orange { 0xffff8c2e };
        inline juce::Colour cream  { 0xfff0ede6 };   // phosphor white, for text that has to be read

        inline juce::Colour charcoal { 0xff292a27 };
        inline juce::Colour paper    { 0xffddd7c4 };
        inline juce::Colour paperHi  { 0xffebe6d5 };   // key faces on the header
        inline juce::Colour paperLo  { 0xffcec8b3 };
        inline juce::Colour rule     { 0xffb1ab97 };
        inline juce::Colour ink      { 0xff2a2924 };   // text on paper
        inline juce::Colour inkDim   { 0xff5a584d };   // secondary text on paper
        inline juce::Colour panel    { 0xff3b3e37 };   // the olive panels
        inline juce::Colour panelHi  { 0xff454840 };
        inline juce::Colour panelLo  { 0xff30332d };
        inline juce::Colour panelEdge{ 0xff5d6056 };
        inline juce::Colour chalk    { 0xffe6e1cf };   // text on panels
        inline juce::Colour chalkDim { 0xffb7b39f };   // secondary text on panels
        inline juce::Colour amber    { 0xfff2a33a };   // lit keys
        inline juce::Colour amberHi  { 0xfff7cb8c };
        inline juce::Colour amberLo  { 0xffe9953a };
        inline juce::Colour amberEdge{ 0xffb8650f };
        inline juce::Colour onAmber  { 0xff2a2924 };   // text on a lit key
        inline juce::Colour steelHi  { 0xffe7e8e5 };
        inline juce::Colour steel    { 0xffcfd0cc };
        inline juce::Colour steelLo  { 0xffa9aaa5 };
        inline juce::Colour woodHi   { 0xff9a6e50 };
        inline juce::Colour wood     { 0xff7e5238 };
        inline juce::Colour woodLo   { 0xff5c3825 };

        // paper surfaces
        inline juce::Colour headHi   { 0xffe5e0ce };   // the header
        inline juce::Colour headLo   { 0xffd4cebb };
        inline juce::Colour headEdge { 0xff6f6b5c };
        inline juce::Colour stripHi  { 0xffe0dac7 };   // the body of a strip
        inline juce::Colour stripLo  { 0xffd2ccb8 };
        inline juce::Colour bandHi   { 0xffe8e3d1 };   // the title band on a panel
        inline juce::Colour bandLo   { 0xffd2ccb8 };
        inline juce::Colour edgeLight{ 0x8cffffff };   // the pale edge under printed things
        inline float keyOutline = 0.8f;                // how strong a key's outline is on the header
        inline float metalGloss = 0.55f;               // the bright top edge of the steel
    }

    // Light is the original cream case. Dark keeps everything and takes the light out of the paper.
    enum class Mode { light, dark };
    void setMode (Mode);

    // Two typefaces: Inter for the case (labels, keys, numbers), Share Tech Mono for what is on the glass.
    enum class Weight { regular, semibold, bold };
    juce::Font sans (float px, Weight = Weight::regular);   // px is the em size, as in CSS
    juce::Font mono (float height);                          // Share Tech Mono
    float textWidth (const juce::Font&, const juce::String&);

    void caption (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Justification, const juce::Font&, juce::Colour);
    // text lit on the glass: a soft bloom round solid phosphor
    void glowText (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Justification, const juce::Font&,
                   juce::Colour, float alpha = 1.0f);

    //==========================================================================
    // Pieces of the case, for anything that has to paint its own.
    void brushedMetal (juce::Graphics&, juce::Rectangle<float>, juce::int64 seed);
    void woodCheek (juce::Graphics&, juce::Rectangle<float>, bool left, juce::int64 seed);
    void panelFrame (juce::Graphics&, juce::Rectangle<int>, const juce::String& title, const juce::String& subtitle);
    // the glass is teal by default; a plugin can tint it (the colour at the middle and at the corners)
    struct Tint { juce::Colour centre { 0xff14332e }, edge { 0xff050d0b }; };
    void crtBezel (juce::Graphics&, juce::Rectangle<int> bezel, juce::Rectangle<int> glass, float radius, Tint = {});
    // scan lines and a vignette over a piece of glass, in the component's own coordinates
    void glassOverlay (juce::Graphics&, juce::Rectangle<float>, float radius);

    inline constexpr int kCheek = 26;       // the walnut sides
    inline constexpr int kPanelHead = 32;   // the cream band on top of a panel
    inline constexpr int kHeaderBottom = 120;

    enum class Icon { none, play, bars };

    // a key cap: lit amber with a bloom, or dark with a pale top edge
    void litKey (juce::Graphics&, juce::Rectangle<float>, float radius, float bloom = 1.0f);
    void darkKey (juce::Graphics&, juce::Rectangle<float>, float radius, bool over, bool down);

    // A knob in its own area: printed ticks, a knurled dark ring, a silver cap and a pointer on the ring.
    struct KnobLook
    {
        float inset = 9.0f;                 // from the area's edge to the ring
        bool big = false;                   // longer ticks, a bigger cap
        bool onPaper = false;               // ticks in ink rather than chalk
        juce::Colour pointer = col::chalk;
    };
    void paintKnob (juce::Graphics&, juce::Rectangle<float> area, float pos01, const KnobLook&, bool hover);
    // a second, lit pointer on the outside of the ring (where something is leaning on the knob)
    void paintKnobTick (juce::Graphics&, juce::Rectangle<float> area, float pos01, const KnobLook&, juce::Colour);

    //==========================================================================
    class Face : public juce::Component
    {
    public:
        struct Theme
        {
            juce::String name;    // in the header, big
            juce::String line1;   // beside it, two small lines
            juce::String line2;
        };

        explicit Face (Theme);
        const Theme& theme() const { return th; }

        // furniture, in face coordinates
        int addPanel (juce::Rectangle<int>, const juce::String& title, const juce::String& subtitle = {});
        void setPanelSubtitle (int panel, const juce::String&);
        void addCrt (juce::Rectangle<int> bezel, juce::Rectangle<int> glass, float radius, Tint = {});
        // a steel band with a title on top of a cream body
        void addStrip (juce::Rectangle<int>, const juce::String& title);
        // anything else printed on the case, drawn after the panels
        void addStatic (std::function<void (juce::Graphics&)>);

        // a control shows its value in the readout glass by calling this
        std::function<void (const juce::String&)> onReadout;
        // called when a control starts a gesture, so the editor can open an undo step
        std::function<void()> onGesture;

        void paint (juce::Graphics&) override;
        void resized() override { cache = {}; }

    private:
        struct Panel { juce::Rectangle<int> r; juce::String title, subtitle; };
        struct Crt { juce::Rectangle<int> bezel, glass; float radius; Tint tint; };
        struct Strip { juce::Rectangle<int> r; juce::String title; };

        void paintCase (juce::Graphics&);

        Theme th;
        std::vector<Panel> panels;
        std::vector<Crt> crts;
        std::vector<Strip> strips;
        std::vector<std::function<void (juce::Graphics&)>> statics;
        juce::Image cache;
        float cacheScale = 0.0f;
    };

    //==========================================================================
    // A knob with its name under it and, if asked, its value under that. The whole component is the drag area.
    class Dial : public juce::Slider
    {
    public:
        enum class Surface { panel, paper };

        Dial (juce::AudioProcessorValueTreeState&, const juce::String& paramId, const juce::String& label,
              float area = 70.0f, Surface = Surface::panel, bool showValue = true, bool big = false);

        // place by knob centre, in face coordinates
        void place (float cx, float cy);

        void paint (juce::Graphics&) override;
        void mouseEnter (const juce::MouseEvent&) override { readout(); repaint(); }
        void mouseExit (const juce::MouseEvent&) override { repaint(); }
        void startedDragging() override;
        void valueChanged() override { readout(); repaint(); }

    private:
        void readout();
        juce::Rectangle<float> knobArea() const { return { ((float) getWidth() - areaSize) * 0.5f, 0.0f, areaSize, areaSize }; }

        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::RangedAudioParameter* param = nullptr;
        juce::String label;
        float areaSize;
        Surface surface;
        bool showValue, big;
    };

    // A lit key. tab: on the cream header, a bigger button with an icon. key: a small outlined key on paper.
    // panel: a small dark key inside an olive panel. Toggle or momentary.
    class Key : public juce::Button
    {
    public:
        enum class Style { tab, key, panel };
        explicit Key (const juce::String& word, Style = Style::panel, Icon = Icon::none);
        void paintButton (juce::Graphics&, bool over, bool down) override;
        // a momentary key blinks when it fires
        void blink() { flashLit = 1.0f; repaint(); }
        void fade() { if (flashLit > 0.0f) { flashLit = juce::jmax (0.0f, flashLit - 0.15f); repaint(); } }
    private:
        Style style;
        Icon icon;
        float flashLit = 0.0f;
    };

    // The preset in a dark field, with < > either side.
    class PresetBar : public juce::Component
    {
    public:
        PresetBar();
        void setPreset (const juce::String& name) { preset = name; repaint(); }
        std::function<void (int)> onStep;
        void paint (juce::Graphics&) override;
        void mouseUp (const juce::MouseEvent&) override;
    private:
        juce::Rectangle<float> leftArrow() const { return { 70.0f, 0.0f, 34.0f, (float) getHeight() }; }
        juce::Rectangle<float> rightArrow() const { return { (float) getWidth() - 34.0f, 0.0f, 34.0f, (float) getHeight() }; }
        juce::String preset;
    };

    // A small CRT that says what the control under the mouse is set to.
    class Readout : public juce::Component, private juce::Timer
    {
    public:
        explicit Readout (const juce::String& idle) : idleText (idle) { setInterceptsMouseClicks (false, false); }
        void show (const juce::String&);
        void paint (juce::Graphics&) override;
    private:
        void timerCallback() override { stopTimer(); shown.clear(); repaint(); }
        juce::String idleText, shown;
    };
}
