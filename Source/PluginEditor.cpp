#include "PluginEditor.h"

using namespace drop::ui;
namespace col = manners::col;
using manners::sans;
using manners::mono;
using manners::Weight;
using manners::caption;
using manners::glowText;

namespace
{
    const juce::Identifier kScaleProp { "uiScale" };

    manners::Face::Theme theme()
    {
        manners::setMode (manners::Mode::dark);
        return { "DROPKICK", "MANNERS! DSP //", "ONE NOTE IN. TROUBLE BELOW." };
    }

    // Where everything sits, in face coordinates (the whole face scales with the window).
    const juce::Rectangle<int> kTracking { 38, 132, 330, 292 }, kScreen { 380, 132, 620, 292 }, kKick { 1012, 132, 390, 292 },
                               kSub1 { 38, 436, 300, 174 }, kSub2 { 350, 436, 300, 174 }, kUp { 662, 436, 300, 174 }, kOut { 974, 436, 428, 174 };
    const juce::Rectangle<int> kBezel { 392, 176, 596, 236 }, kGlass { 400, 184, 580, 220 };
    constexpr float kRow1 = 215.0f, kRow2 = 341.0f, kRowB = 521.0f;

    // night footy: grass under lights, chalk lines, a red ball
    const juce::Colour kChalk (0xfff0ede6), kBall (0xffff6a4d), kGrass (0xff9be27a), kLights (0xffffd75e);
    const manners::Tint kGlassTint { juce::Colour (0xff17301a), juce::Colour (0xff050b06) };

    juce::String aboutLine()
    {
        const juce::String date (__DATE__);
        const auto parts = juce::StringArray::fromTokens (date, " ", "");
        const auto when = parts.size() == 3 ? parts[1] + " " + parts[0].toUpperCase() + " " + parts[2] : date;
        return "DROPKICK " + juce::String (DROPKICK_VERSION) + ", BUILT " + when;
    }

    juce::String noteName (float hz, int octaves)
    {
        if (hz <= 0.0f)
            return {};
        const int n = juce::roundToInt (69.0 + 12.0 * std::log2 (hz / 440.0)) + 12 * octaves;
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        // Logic calls middle C C3
        return juce::String (names[((n % 12) + 12) % 12]) + juce::String ((int) std::floor (n / 12.0) - 2);
    }

    void say (juce::Component& c, const juce::String& s)
    {
        if (auto* f = c.findParentComponentOfClass<manners::Face>())
            if (f->onReadout)
                f->onReadout (s);
    }
}

//==============================================================================
ParamKey::ParamKey (DropkickProcessor& p, const juce::String& id, const juce::String& word, int idx)
    : manners::Key (word), proc (p), param (p.apvts.getParameter (id)), index (idx)
{
    jassert (param != nullptr);
    setTitle (param->getName (100) + " " + word);
    onClick = [this]
    {
        proc.presets->beginGesture ("Switch");
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->convertTo0to1 ((float) index));
        param->endChangeGesture();
        refresh();
        say (*this, param->getName (60).toUpperCase() + "   " + param->getCurrentValueAsText().toUpperCase());
    };
    refresh();
}

void ParamKey::refresh()
{
    const bool on = juce::roundToInt (param->convertFrom0to1 (param->getValue())) == index;
    if (on != getToggleState())
        setToggleState (on, juce::dontSendNotification);
}

//==============================================================================
Monitor::Monitor (DropkickProcessor& p) : proc (p)
{
    setTitle ("Monitor: your note and its octaves");
    setInterceptsMouseClicks (false, false);
}

void Monitor::say (const juce::String& s) { shown = s; shownUntil = now + 1.4; }

void Monitor::tick (double t)
{
    now = t;
    auto& sc = proc.engine.scope;
    if (sc.ready.load (std::memory_order_acquire))
    {
        wave = sc.wave;
        sc.ready.store (false, std::memory_order_release);
    }
    for (size_t w = 0; w < 4; ++w)
    {
        float pk = 0;
        for (float v : wave[w]) pk = juce::jmax (pk, std::abs (v));
        size[w] += 0.3f * (pk - size[w]);
    }
    open = proc.engine.uiOpen.load();
    hz = open ? proc.engine.uiHz.load() : 0.0f;
    squash += 0.3f * (proc.engine.uiSquash.load() - squash);
    poly = proc.apvts.getRawParameterValue (ParamIDs::engine)->load() > 0.5f;
    boot = proc.apvts.getRawParameterValue (ParamIDs::boot)->load() > 0.5f;
    repaint();
}

void Monitor::paint (juce::Graphics& g)
{
    const float w = (float) getWidth(), h = (float) getHeight();
    const bool showing = now < shownUntil;
    glowText (g, showing ? shown : juce::String (boot ? "BOOT IN" : "DROPKICK"), { 16.0f, 8.0f, w - 230.0f, 24.0f }, juce::Justification::centredLeft,
              mono (17.0f).withExtraKerningFactor (0.1f), showing ? kChalk : boot ? kBall : kGrass, showing || boot ? 1.0f : 0.85f);

    const juce::String state = ! open ? "WAITING" : poly ? "CHORDS WELCOME" : hz > 0 ? "GOT IT" : "GUESSING";
    glowText (g, state, { w - 216.0f, 8.0f, 200.0f, 24.0f }, juce::Justification::centredRight,
              mono (15.0f).withExtraKerningFactor (0.08f), ! open || hz > 0 || poly ? kGrass : kLights, 0.85f);

    struct Lane { size_t w; const char* name; int octave; juce::Colour c; const char* level; };
    const Lane lanes[4] = { { 3, "UP", 1, kLights, ParamIDs::up }, { 0, "NOTE", 0, kChalk, nullptr },
                            { 1, "SUB 1", -1, kBall, ParamIDs::sub1 }, { 2, "SUB 2", -2, kBall, ParamIDs::sub2 } };
    const float top = 38.0f, laneH = (h - top - 12.0f) / 4.0f, x0 = 78.0f, x1 = w - 66.0f;
    for (int i = 0; i < 4; ++i)
    {
        const auto& ln = lanes[i];
        const float cy = top + laneH * ((float) i + 0.5f);
        const bool on = ln.level == nullptr || (boot && i >= 2) || proc.apvts.getRawParameterValue (ln.level)->load() > 0.005f;
        g.setColour (kGrass.withAlpha (0.20f));
        g.fillRect (x0, cy - 0.5f, x1 - x0, 1.0f);
        glowText (g, ln.name, { 16.0f, cy - 9.0f, 58.0f, 18.0f }, juce::Justification::centredLeft, mono (14.0f), ln.c, on ? 0.95f : 0.5f);
        if (! poly && hz > 0 && on)
            glowText (g, noteName (hz, ln.octave), { x1 + 4.0f, cy - 9.0f, 46.0f, 18.0f }, juce::Justification::centredRight, mono (15.0f), ln.c, 0.95f);
        const float s = size[ln.w];
        if (! on || s < 0.0008f)
            continue;
        // quiet things are drawn small but never vanish while they are sounding
        const float gain = std::pow (juce::jmin (1.0f, s * 1.6f), 0.35f) / juce::jmax (s, 0.0008f) * laneH * 0.42f;
        juce::Path p;
        const auto& v = wave[ln.w];
        for (int k = 0; k < drop::Scope::kPoints; ++k)
        {
            const float x = x0 + (x1 - x0) * (float) k / (float) (drop::Scope::kPoints - 1);
            const float y = cy - juce::jlimit (-laneH * 0.48f, laneH * 0.48f, v[(size_t) k] * gain);
            if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        const float a = open ? 1.0f : 0.4f;
        g.setColour (ln.c.withAlpha (0.17f * a));
        g.strokePath (p, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved));
        g.setColour (ln.c.withAlpha (0.95f * a));
        g.strokePath (p, juce::PathStrokeType (1.7f, juce::PathStrokeType::curved));
    }
    manners::glassOverlay (g, getLocalBounds().toFloat(), 12.0f);
}

//==============================================================================
DropkickEditor::DropkickEditor (DropkickProcessor& p)
    : juce::AudioProcessorEditor (&p), proc (p), face (theme()),
      menu (*p.presets, { [this] (float s) { setScale (s); }, [this] { return scale(); }, aboutLine() })
{
    addAndMakeVisible (face);
    face.setBounds (0, 0, kFaceW, kFaceH);

    face.addPanel (kTracking, "TRACKING");
    face.addPanel (kScreen, "THE FALL");
    face.addPanel (kKick, "KICK");
    face.addPanel (kSub1, "SUB 1", "ONE DOWN");
    face.addPanel (kSub2, "SUB 2", "TWO DOWN");
    face.addPanel (kUp, "UP", "ONE UP");
    face.addPanel (kOut, "OUTPUT");
    face.addCrt (kBezel, kGlass, 12.0f, kGlassTint);
    face.addStatic ([] (juce::Graphics& g)
    {
        const auto f = sans (11.5f, Weight::semibold).withExtraKerningFactor (0.06f);
        caption (g, "ENGINE", { 54.0f, 180.0f, 70.0f, 28.0f }, juce::Justification::centredLeft, f, col::chalk);
        caption (g, "RANGE", { 54.0f, 218.0f, 70.0f, 28.0f }, juce::Justification::centredLeft, f, col::chalk);
    });

    auto dial = [this] (const char* id, const char* label, float cx, float cy, float area = 70.0f, bool big = false)
    {
        auto d = std::make_unique<manners::Dial> (proc.apvts, id, label, area, manners::Dial::Surface::panel, true, big);
        face.addAndMakeVisible (*d);
        d->place (cx, cy);
        dials.push_back (std::move (d));
    };
    auto key = [this] (const char* id, const char* word, int index, juce::Rectangle<int> visual)
    {
        auto k = std::make_unique<ParamKey> (proc, id, word, index);
        face.addAndMakeVisible (*k);
        k->setBounds (visual.expanded (4));
        keys.push_back (std::move (k));
    };

    key (ParamIDs::engine, "DIVIDE", 0, { 124, 180, 110, 28 });
    key (ParamIDs::engine, "POLY", 1, { 242, 180, 110, 28 });
    key (ParamIDs::range, "BASS", 0, { 124, 218, 70, 28 });
    key (ParamIDs::range, "GUITAR", 1, { 203, 218, 70, 28 });
    key (ParamIDs::range, "SYNTH", 2, { 282, 218, 70, 28 });
    dial (ParamIDs::grip, "GRIP", 126.0f, kRow2 - 8.0f, 84.0f, true);
    dial (ParamIDs::follow, "FOLLOW", 280.0f, kRow2 - 8.0f);

    dial (ParamIDs::kick, "KICK", 1140.0f, 276.0f, 150.0f, true);
    dial (ParamIDs::tone, "TONE", 1326.0f, kRow1);
    dial (ParamIDs::bite, "BITE", 1326.0f, kRow2);

    dial (ParamIDs::sub1, "LEVEL", 118.0f, kRowB, 84.0f, true);
    dial (ParamIDs::shape1, "SHAPE", 258.0f, kRowB);
    dial (ParamIDs::sub2, "LEVEL", 430.0f, kRowB, 84.0f, true);
    dial (ParamIDs::shape2, "SHAPE", 570.0f, kRowB);
    dial (ParamIDs::up, "LEVEL", 742.0f, kRowB, 84.0f, true);
    dial (ParamIDs::width, "WIDTH", 882.0f, kRowB);
    dial (ParamIDs::in, "IN", 1052.0f, kRowB);
    dial (ParamIDs::dry, "DRY", 1188.0f, kRowB, 84.0f, true);
    dial (ParamIDs::out, "OUT", 1324.0f, kRowB);

    face.addAndMakeVisible (monitor);
    monitor.setBounds (kGlass);
    face.onReadout = [this] (const juce::String& s) { monitor.say (s); };
    face.onGesture = [this] { proc.presets->beginGesture ("Turn knob"); };

    // BOOT is momentary: down writes 1, release writes 0.
    face.addAndMakeVisible (bootKey);
    bootKey.setBounds (juce::Rectangle<int> (1286, 25, 104, 34).expanded (6));
    bootKey.setTitle ("Boot: hold for all subs, no dry");
    bootKey.onStateChange = [this]
    {
        auto* b = proc.apvts.getParameter (ParamIDs::boot);
        const float v = bootKey.isDown() ? 1.0f : 0.0f;
        if (! juce::exactlyEqual (b->getValue(), v))
        {
            b->beginChangeGesture();
            b->setValueNotifyingHost (v);
            b->endChangeGesture();
        }
    };

    face.addAndMakeVisible (presetBar);
    presetBar.setBounds (200, 76, 400, 36);
    presetBar.onStep = [this] (int d) { proc.presets->step (d); };
    face.addAndMakeVisible (menuKey);
    menuKey.setBounds (juce::Rectangle<int> (1286, 75, 104, 38).expanded (4));
    menuKey.setTitle ("Menu");
    menuKey.onClick = [this] { if (menu.isOpen()) menu.close(); else menu.open(); };
    face.addChildComponent (menu);

    setResizable (true, true);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) kFaceW / (double) kFaceH);
    setResizeLimits (kFaceW / 2, kFaceH / 2, (int) (kFaceW * 1.6), (int) (kFaceH * 1.6));
    setScale (juce::jlimit (0.5f, 1.6f, (float) (double) proc.apvts.state.getProperty (kScaleProp, 0.9)));

    advance (0.0);
    startTimerHz (30);
}

DropkickEditor::~DropkickEditor() { stopTimer(); }

void DropkickEditor::setScale (float s)
{
    setSize (juce::roundToInt ((float) kFaceW * s), juce::roundToInt ((float) kFaceH * s));
}

void DropkickEditor::resized()
{
    face.setTransform (juce::AffineTransform::scale (scale()));
    proc.apvts.state.setProperty (kScaleProp, scale(), nullptr);
}

void DropkickEditor::openMenu (manners::MenuCard::Page page)
{
    menu.open();
    if (page != manners::MenuCard::Page::main)
        menu.show (page);
}

void DropkickEditor::advance (double dt)
{
    t += dt;
    monitor.tick (t);
    for (auto& k : keys)
        k->refresh();
    const bool booting = proc.apvts.getRawParameterValue (ParamIDs::boot)->load() > 0.5f;
    if (booting != bootKey.getToggleState())
        bootKey.setToggleState (booting, juce::dontSendNotification);

    const auto name = proc.presets->currentName().toUpperCase();
    if (name != shownPreset)
    {
        shownPreset = name;
        presetBar.setPreset (name);
    }
}
