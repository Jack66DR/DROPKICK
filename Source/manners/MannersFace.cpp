#include "MannersFace.h"
#include "BinaryData.h"

namespace manners
{
//==============================================================================
// type

juce::Font sans (float px, Weight w)
{
    static juce::Typeface::Ptr faces[3] = {
        juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize),
        juce::Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize),
        juce::Typeface::createSystemTypefaceFor (BinaryData::InterBold_ttf, BinaryData::InterBold_ttfSize) };
    return juce::Font (juce::FontOptions (faces[(int) w]).withPointHeight (px));
}

juce::Font mono (float height)
{
    static juce::Typeface::Ptr stm = juce::Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf,
                                                                             BinaryData::ShareTechMonoRegular_ttfSize);
    // JUCE font height includes the descender, so it reads smaller than a CSS px size.
    return juce::Font (juce::FontOptions (stm).withHeight (height * 1.25f));
}

float textWidth (const juce::Font& f, const juce::String& s)
{
    return juce::GlyphArrangement::getStringWidth (f, s);
}

void caption (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Justification j,
              const juce::Font& f, juce::Colour c)
{
    g.setFont (f);
    g.setColour (c);
    g.drawText (text, r, j, false);
}

void glowText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> r, juce::Justification j,
               const juce::Font& f, juce::Colour c, float alpha)
{
    g.setFont (f);
    static const float offs[8][2] = { { -1.6f, 0.0f }, { 1.6f, 0.0f }, { 0.0f, -1.6f }, { 0.0f, 1.6f },
                                      { -1.1f, -1.1f }, { 1.1f, 1.1f }, { -1.1f, 1.1f }, { 1.1f, -1.1f } };
    g.setColour (c.withAlpha (0.10f * alpha));
    for (auto& o : offs)
        g.drawText (text, r.translated (o[0], o[1]), j, false);
    g.setColour (c.withAlpha (alpha));
    g.drawText (text, r, j, false);
}


void setMode (Mode m)
{
    using juce::Colour;
    if (m == Mode::light)
    {
        col::charcoal = Colour (0xff292a27);
        col::paper = Colour (0xffddd7c4); col::paperHi = Colour (0xffebe6d5); col::paperLo = Colour (0xffcec8b3);
        col::rule = Colour (0xffb1ab97); col::ink = Colour (0xff2a2924); col::inkDim = Colour (0xff5a584d);
        col::panel = Colour (0xff3b3e37); col::panelHi = Colour (0xff454840); col::panelLo = Colour (0xff30332d);
        col::panelEdge = Colour (0xff5d6056); col::chalk = Colour (0xffe6e1cf); col::chalkDim = Colour (0xffb7b39f);
        col::steelHi = Colour (0xffe7e8e5); col::steel = Colour (0xffcfd0cc); col::steelLo = Colour (0xffa9aaa5);
        col::woodHi = Colour (0xff9a6e50); col::wood = Colour (0xff7e5238); col::woodLo = Colour (0xff5c3825);
        col::headHi = Colour (0xffe5e0ce); col::headLo = Colour (0xffd4cebb); col::headEdge = Colour (0xff6f6b5c);
        col::stripHi = Colour (0xffe0dac7); col::stripLo = Colour (0xffd2ccb8);
        col::bandHi = Colour (0xffe8e3d1); col::bandLo = Colour (0xffd2ccb8);
        col::edgeLight = Colour (0x8cffffff); col::keyOutline = 0.8f; col::metalGloss = 0.55f;
    }
    else
    {
        col::charcoal = Colour (0xff121311);
        col::paper = Colour (0xff23241f); col::paperHi = Colour (0xff3b3c36); col::paperLo = Colour (0xff2a2b26);
        col::rule = Colour (0xff45473e); col::ink = Colour (0xfff0ede6); col::inkDim = Colour (0xffbdb9a6);
        col::panel = Colour (0xff2b2e28); col::panelHi = Colour (0xff353832); col::panelLo = Colour (0xff20231e);
        col::panelEdge = Colour (0xff4f5248); col::chalk = Colour (0xffece8d8); col::chalkDim = Colour (0xffb9b5a1);
        col::steelHi = Colour (0xff6a6c68); col::steel = Colour (0xff51534f); col::steelLo = Colour (0xff393b37);
        col::woodHi = Colour (0xff6a4a34); col::wood = Colour (0xff4e3324); col::woodLo = Colour (0xff35221a);
        col::headHi = Colour (0xff2c2d28); col::headLo = Colour (0xff1e1f1b); col::headEdge = Colour (0xff0a0a09);
        col::stripHi = Colour (0xff2c2d28); col::stripLo = Colour (0xff22231f);
        col::bandHi = Colour (0xff42443c); col::bandLo = Colour (0xff32342d);
        col::edgeLight = Colour (0x14ffffff); col::keyOutline = 0.42f; col::metalGloss = 0.22f;
    }
}

//==============================================================================
// the case

void brushedMetal (juce::Graphics& g, juce::Rectangle<float> r, juce::int64 seed)
{
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (r.toNearestInt());
    juce::ColourGradient grad (col::steelHi, 0.0f, r.getY(), col::steelLo, 0.0f, r.getBottom(), false);
    grad.addColour (0.4, col::steel);
    g.setGradientFill (grad);
    g.fillRect (r);
    juce::Random rnd (seed);
    const int rows = juce::roundToInt (r.getHeight());
    for (int row = 0; row < rows; ++row)
        for (int k = 0; k < 7; ++k)
        {
            const float x0 = r.getX() + rnd.nextFloat() * r.getWidth();
            const float len = 40.0f + rnd.nextFloat() * 320.0f;
            g.setColour ((rnd.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.02f + rnd.nextFloat() * 0.06f));
            g.fillRect (x0, r.getY() + (float) row, len, 1.0f);
        }
    g.setColour (juce::Colours::white.withAlpha (col::metalGloss));
    g.fillRect (r.getX(), r.getY(), r.getWidth(), 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.30f));
    g.fillRect (r.getX(), r.getBottom() - 1.0f, r.getWidth(), 1.0f);
}

void woodCheek (juce::Graphics& g, juce::Rectangle<float> r, bool left, juce::int64 seed)
{
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (r.toNearestInt());
    const float xOut = left ? r.getX() : r.getRight(), xIn = left ? r.getRight() : r.getX();
    juce::ColourGradient base (col::woodHi, xOut, 0.0f, col::woodLo, xIn, 0.0f, false);
    base.addColour (0.4, col::wood);
    g.setGradientFill (base);
    g.fillRect (r);
    juce::Random rnd (seed);
    for (int i = 0; i < 90; ++i)
    {
        const float x = r.getX() + rnd.nextFloat() * r.getWidth();
        const float w = 0.6f + rnd.nextFloat() * 1.8f;
        const float wob = (rnd.nextFloat() - 0.5f) * 5.0f;
        juce::Path p;
        p.startNewSubPath (x, r.getY());
        p.cubicTo (x + wob, r.getY() + r.getHeight() * 0.3f, x - wob * 1.4f, r.getY() + r.getHeight() * 0.65f,
                   x + wob * 0.5f, r.getBottom());
        g.setColour ((rnd.nextBool() ? col::woodLo : col::woodHi).withAlpha (0.08f + rnd.nextFloat() * 0.22f));
        g.strokePath (p, juce::PathStrokeType (w));
    }
    for (int i = 0; i < 40; ++i)   // pores
    {
        g.setColour (col::woodLo.withAlpha (0.10f + rnd.nextFloat() * 0.12f));
        g.fillRect (r.getX() + rnd.nextFloat() * r.getWidth(), r.getY() + rnd.nextFloat() * r.getHeight(), 1.0f, 3.0f + rnd.nextFloat() * 8.0f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.16f));
    g.fillRect (left ? r.getX() : r.getRight() - 1.5f, r.getY(), 1.5f, r.getHeight());
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRect (left ? r.getRight() - 1.5f : r.getX(), r.getY(), 1.5f, r.getHeight());
}

void panelFrame (juce::Graphics& g, juce::Rectangle<int> ri, const juce::String& title, const juce::String& sub)
{
    const auto r = ri.toFloat();
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.0f).expanded (1.0f), 9.0f);
    juce::ColourGradient bg (col::panelHi, 0.0f, r.getY(), col::panelLo, 0.0f, r.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (col::panelEdge.withAlpha (0.75f));
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);

    juce::Path band;
    band.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), (float) kPanelHead, 8.0f, 8.0f, true, true, false, false);
    juce::ColourGradient hg (col::bandHi, 0.0f, r.getY(), col::bandLo, 0.0f, r.getY() + (float) kPanelHead, false);
    g.setGradientFill (hg);
    g.fillPath (band);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRect (r.getX() + 1.0f, r.getY() + (float) kPanelHead, r.getWidth() - 2.0f, 1.0f);

    const auto head = juce::Rectangle<float> (r.getX() + 16.0f, r.getY(), r.getWidth() - 32.0f, (float) kPanelHead);
    caption (g, title, head, juce::Justification::centredLeft, sans (14.0f, Weight::bold).withExtraKerningFactor (0.05f), col::ink);
    caption (g, sub, head, juce::Justification::centredRight, sans (12.5f), col::inkDim);
}

void crtBezel (juce::Graphics& g, juce::Rectangle<int> bezelI, juce::Rectangle<int> glassI, float radius, Tint tint)
{
    const auto b = bezelI.toFloat(), gl = glassI.toFloat();
    juce::ColourGradient bg (juce::Colour (0xff4b514c), 0.0f, b.getY(), juce::Colour (0xff181b19), 0.0f, b.getBottom(), false);
    g.setGradientFill (bg);
    g.fillRoundedRectangle (b, radius + 4.0f);
    g.setColour (juce::Colours::white.withAlpha (0.12f));
    g.drawRoundedRectangle (b.reduced (0.5f), radius + 4.0f, 1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (gl.expanded (1.5f), radius + 1.5f, 2.0f);

    juce::Path gp;
    gp.addRoundedRectangle (gl, radius);
    juce::ColourGradient glassG (tint.centre, gl.getCentreX(), gl.getCentreY(),
                                 tint.edge, gl.getX(), gl.getY(), true);
    g.setGradientFill (glassG);
    g.fillPath (gp);

    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (gp);
    juce::Path glare;   // a faint glare in the top left corner
    glare.addEllipse (gl.getX() - gl.getWidth() * 0.25f, gl.getY() - gl.getHeight() * 0.55f, gl.getWidth() * 0.85f, gl.getHeight() * 0.8f);
    g.setColour (juce::Colours::white.withAlpha (0.035f));
    g.fillPath (glare);
    g.setColour (juce::Colours::black.withAlpha (0.55f));   // the glass sits in the bezel: a soft dark edge inside it
    g.drawRoundedRectangle (gl.reduced (1.5f), radius, 3.0f);
}

void glassOverlay (juce::Graphics& g, juce::Rectangle<float> r, float radius)
{
    juce::Path clip;
    clip.addRoundedRectangle (r, radius);
    juce::Graphics::ScopedSaveState ss (g);
    g.reduceClipRegion (clip);
    g.setColour (juce::Colours::black.withAlpha (0.24f));
    for (float y = r.getY(); y < r.getBottom(); y += 3.0f)
        g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
    juce::ColourGradient v (juce::Colours::transparentBlack, r.getCentreX(), r.getCentreY(),
                            juce::Colours::black.withAlpha (0.5f), r.getX(), r.getY(), true);
    v.addColour (0.62, juce::Colours::transparentBlack);
    g.setGradientFill (v);
    g.fillRect (r);
}

//==============================================================================
// knobs

namespace
{
    constexpr float kStart = juce::MathConstants<float>::pi * 1.25f, kEnd = juce::MathConstants<float>::pi * 2.75f;

    juce::Point<float> polar (juce::Point<float> c, float a, float r) { return { c.x + r * std::sin (a), c.y - r * std::cos (a) }; }
}

void paintKnob (juce::Graphics& g, juce::Rectangle<float> area, float pos, const KnobLook& look, bool over)
{
    const auto c = area.getCentre();
    const bool big = look.big;
    const float R = std::min (area.getWidth(), area.getHeight()) * 0.5f - look.inset;   // the dark ring
    const float angle = kStart + juce::jlimit (0.0f, 1.0f, pos) * (kEnd - kStart);

    // printed ticks round the outside, longer at the ends and the middle
    constexpr int ticks = 11;
    for (int i = 0; i < ticks; ++i)
    {
        const float a = kStart + (float) i / (float) (ticks - 1) * (kEnd - kStart);
        const bool major = i == 0 || i == ticks - 1 || i == (ticks - 1) / 2;
        const float r0 = R + (big ? 3.5f : 2.5f);
        const float r1 = r0 + (major ? (big ? 6.0f : 4.0f) : (big ? 3.5f : 2.5f));
        const auto p0 = polar (c, a, r0), p1 = polar (c, a, r1);
        g.setColour ((look.onPaper ? col::ink : col::chalk).withAlpha (major ? 0.8f : 0.45f));
        g.drawLine (p0.x, p0.y, p1.x, p1.y, major ? 1.4f : 1.0f);
    }

    // a soft shadow under the knob
    g.setColour (juce::Colours::black.withAlpha (big ? 0.28f : 0.45f));
    g.fillEllipse (c.x - R, c.y - R + (big ? 3.0f : 1.8f), R * 2.0f, R * 2.0f);

    // the dark ring, knurled at the rim
    juce::ColourGradient ring (juce::Colour (0xff62635b), c.x - R * 0.55f, c.y - R * 0.75f,
                               juce::Colour (0xff131411), c.x + R * 0.65f, c.y + R * 0.85f, false);
    g.setGradientFill (ring);
    g.fillEllipse (c.x - R, c.y - R, R * 2.0f, R * 2.0f);
    constexpr int knurls = 30;
    for (int i = 0; i < knurls; ++i)
    {
        const float a = (float) i / (float) knurls * juce::MathConstants<float>::twoPi;
        const auto p0 = polar (c, a, R * 0.88f), p1 = polar (c, a, R * 0.99f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawLine (p0.x, p0.y, p1.x, p1.y, 1.0f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.2f));
    g.drawEllipse (c.x - R + 0.5f, c.y - R + 0.5f, R * 2.0f - 1.0f, R * 2.0f - 1.0f, 1.0f);

    // the steel cap
    const float cr = R * 0.66f;
    const auto cap = juce::Rectangle<float> (cr * 2.0f, cr * 2.0f).withCentre (c);
    juce::ColourGradient cg (juce::Colour (0xfff4f4f1), c.x - cr * 0.7f, c.y - cr * 0.8f,
                             juce::Colour (0xff8b8c88), c.x + cr * 0.8f, c.y + cr * 0.9f, false);
    cg.addColour (0.45, juce::Colour (0xffc9cac6));
    g.setGradientFill (cg);
    g.fillEllipse (cap);
    const int grooves = big ? 5 : 3;
    for (int i = 1; i <= grooves; ++i)
    {
        const float rr = cr * (float) i / (float) (grooves + 1);
        g.setColour (juce::Colours::black.withAlpha (0.07f));
        g.drawEllipse (c.x - rr, c.y - rr, rr * 2.0f, rr * 2.0f, 0.8f);
    }
    for (float a0 : { 0.55f, 0.55f + juce::MathConstants<float>::pi })   // two bright wedges, like turned metal
    {
        juce::Path wedge;
        wedge.addPieSegment (cap, a0 - 0.28f, a0 + 0.28f, 0.0f);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        g.fillPath (wedge);
    }
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawEllipse (cap, 1.0f);

    // the pointer sits on the dark ring
    const auto p0 = polar (c, angle, cr + 1.2f), p1 = polar (c, angle, R - 1.8f);
    juce::Path ptr;
    ptr.startNewSubPath (p0);
    ptr.lineTo (p1);
    g.setColour (look.pointer);
    g.strokePath (ptr, juce::PathStrokeType (big ? 3.0f : 2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (over)
    {
        g.setColour (col::amber.withAlpha (0.85f));
        g.drawEllipse (c.x - R - 1.8f, c.y - R - 1.8f, R * 2.0f + 3.6f, R * 2.0f + 3.6f, 1.4f);
    }
}

void paintKnobTick (juce::Graphics& g, juce::Rectangle<float> area, float pos, const KnobLook& look, juce::Colour colour)
{
    const auto c = area.getCentre();
    const float R = std::min (area.getWidth(), area.getHeight()) * 0.5f - look.inset;
    const float a = kStart + juce::jlimit (0.0f, 1.0f, pos) * (kEnd - kStart);
    const auto p0 = polar (c, a, R + 2.0f), p1 = polar (c, a, R + (look.big ? 9.5f : 7.5f));
    juce::Path p;
    p.startNewSubPath (p0);
    p.lineTo (p1);
    g.setColour (colour.withAlpha (0.25f));
    g.strokePath (p, juce::PathStrokeType (5.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (colour);
    g.strokePath (p, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

//==============================================================================
Face::Face (Theme t) : th (std::move (t))
{
    setOpaque (true);
}

int Face::addPanel (juce::Rectangle<int> r, const juce::String& title, const juce::String& sub)
{
    panels.push_back ({ r, title, sub });
    cache = {};
    return (int) panels.size() - 1;
}

void Face::setPanelSubtitle (int i, const juce::String& s)
{
    if (juce::isPositiveAndBelow (i, (int) panels.size()) && panels[(size_t) i].subtitle != s)
    {
        panels[(size_t) i].subtitle = s;
        cache = {};
        repaint();
    }
}

void Face::addCrt (juce::Rectangle<int> bezel, juce::Rectangle<int> glass, float radius, Tint tint)
{
    crts.push_back ({ bezel, glass, radius, tint });
    cache = {};
}

void Face::addStrip (juce::Rectangle<int> r, const juce::String& title)
{
    strips.push_back ({ r, title });
    cache = {};
}

void Face::addStatic (std::function<void (juce::Graphics&)> f)
{
    statics.push_back (std::move (f));
    cache = {};
}

void Face::paintCase (juce::Graphics& g)
{
    const float W = (float) getWidth(), H = (float) getHeight(), ck = (float) kCheek;
    g.fillAll (col::charcoal);

    // the top and bottom steel
    brushedMetal (g, { ck, 0.0f, W - 2.0f * ck, 16.0f }, 11);
    brushedMetal (g, { ck, H - 14.0f, W - 2.0f * ck, 14.0f }, 29);

    // the header on cream paper, in two rows
    const juce::Rectangle<float> head (ck, 16.0f, W - 2.0f * ck, 104.0f);
    {
        juce::ColourGradient pg (col::headHi, 0.0f, head.getY(), col::headLo, 0.0f, head.getBottom(), false);
        g.setGradientFill (pg);
        g.fillRect (head);
        g.setColour (col::rule);
        g.fillRect (head.getX(), 68.0f, head.getWidth(), 1.0f);
        g.setColour (col::edgeLight);
        g.fillRect (head.getX(), 69.0f, head.getWidth(), 1.0f);
        g.setColour (col::headEdge);
        g.fillRect (head.getX(), 119.0f, head.getWidth(), 1.0f);
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.fillRect (head.getX(), 120.0f, head.getWidth(), 2.0f);
    }

    // the name, printed into the paper: a pale edge underneath
    {
        const auto f = sans (34.0f, Weight::bold).withExtraKerningFactor (0.02f);
        const float nw = textWidth (f, th.name) + 8.0f;
        const juce::Rectangle<float> r (50.0f, 21.0f, nw, 44.0f);
        g.setColour (col::edgeLight);
        g.setFont (f);
        g.drawText (th.name, r.translated (0.0f, 1.0f), juce::Justification::centredLeft, false);
        g.setColour (col::ink);
        g.drawText (th.name, r, juce::Justification::centredLeft, false);

        const float dx = 50.0f + nw + 28.0f;
        g.setColour (col::rule);
        g.fillRect (dx, 29.0f, 1.0f, 28.0f);
        const auto sf = sans (12.5f, Weight::regular).withExtraKerningFactor (0.04f);
        caption (g, th.line1, { dx + 16.0f, 24.0f, 300.0f, 18.0f }, juce::Justification::centredLeft, sf, col::ink);
        caption (g, th.line2, { dx + 16.0f, 40.0f, 300.0f, 18.0f }, juce::Justification::centredLeft, sf, col::ink);
    }
    caption (g, "Preset", { 50.0f, 76.0f, 140.0f, 36.0f }, juce::Justification::centredLeft, sans (15.0f, Weight::bold), col::ink);

    for (auto& p : panels)
        panelFrame (g, p.r, p.title, p.subtitle);

    for (auto& s : strips)
    {
        const auto bs = s.r.toFloat();
        const juce::Rectangle<float> body (bs.getX(), bs.getY() + 26.0f, bs.getWidth(), bs.getHeight() - 26.0f);
        juce::ColourGradient pg (col::stripHi, 0.0f, body.getY(), col::stripLo, 0.0f, body.getBottom(), false);
        g.setGradientFill (pg);
        g.fillRect (body);
        brushedMetal (g, { bs.getX(), bs.getY(), bs.getWidth(), 26.0f }, 47);
        caption (g, s.title, { bs.getX() + 16.0f, bs.getY(), 600.0f, 26.0f }, juce::Justification::centredLeft,
                 sans (13.0f, Weight::bold).withExtraKerningFactor (0.05f), col::ink);
    }

    for (auto& c : crts)
        crtBezel (g, c.bezel, c.glass, c.radius, c.tint);

    for (auto& f : statics)
        f (g);

    // the cheeks go on last, so their edge shadow falls over the case
    woodCheek (g, { 0.0f, 0.0f, ck, H }, true, 5);
    woodCheek (g, { W - ck, 0.0f, ck, H }, false, 17);
    for (int side = 0; side < 2; ++side)
    {
        const float x = side == 0 ? ck : W - ck - 7.0f;
        juce::ColourGradient sh (juce::Colours::black.withAlpha (0.32f), side == 0 ? x : x + 7.0f, 0.0f,
                                 juce::Colours::transparentBlack, side == 0 ? x + 7.0f : x, 0.0f, false);
        g.setGradientFill (sh);
        g.fillRect (x, 0.0f, 7.0f, H);
    }
}

void Face::paint (juce::Graphics& g)
{
    // the case never changes while you play, so draw it once at the screen's own resolution
    const float s = juce::jlimit (0.25f, 8.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (cache.isNull() || std::abs (s - cacheScale) > 0.01f)
    {
        cache = juce::Image (juce::Image::RGB, juce::jmax (1, (int) std::ceil ((float) getWidth() * s)),
                             juce::jmax (1, (int) std::ceil ((float) getHeight() * s)), false, juce::SoftwareImageType());
        juce::Graphics cg (cache);
        cg.addTransform (juce::AffineTransform::scale (s));
        cg.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        paintCase (cg);
        cacheScale = s;
    }
    g.drawImageTransformed (cache, juce::AffineTransform::scale (1.0f / s));
}

//==============================================================================
static Face* faceOf (juce::Component& c) { return c.findParentComponentOfClass<Face>(); }

Dial::Dial (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& text_,
            float area, Surface s, bool value, bool isBig)
    : label (text_), areaSize (area), surface (s), showValue (value), big (isBig)
{
    setSliderStyle (juce::Slider::RotaryVerticalDrag);
    setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    setMouseDragSensitivity (240);
    setVelocityBasedMode (false);
    setTitle (label);

    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, *this);
    param = state.getParameter (paramId);
    if (param != nullptr)
        setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
}

void Dial::place (float cx, float cy)
{
    const float lw = textWidth (sans (11.5f, Weight::semibold).withExtraKerningFactor (0.06f), label) + 10.0f;
    const float w = juce::jmax (areaSize + 14.0f, lw, 84.0f);
    const float h = areaSize + 4.0f + 16.0f + (showValue ? 16.0f : 0.0f);
    setBounds (juce::Rectangle<float> (cx - w * 0.5f, cy - areaSize * 0.5f, w, h).getSmallestIntegerContainer());
}

void Dial::paint (juce::Graphics& g)
{
    const bool paper = surface == Surface::paper;
    const auto area = knobArea();

    KnobLook look;
    look.inset = big ? 10.5f : 10.0f;
    look.big = big;
    look.onPaper = paper;
    look.pointer = col::cream;
    paintKnob (g, area, (float) valueToProportionOfLength (getValue()), look, isMouseOverOrDragging());

    auto line = juce::Rectangle<float> (0.0f, area.getBottom() + 2.0f, (float) getWidth(), 16.0f);
    caption (g, label, line, juce::Justification::centred, sans (11.5f, Weight::semibold).withExtraKerningFactor (0.06f),
             paper ? col::ink : col::chalk);
    if (showValue && param != nullptr)
    {
        auto v = param->getCurrentValueAsText().toUpperCase().upToFirstOccurrenceOf (" (", false, false);
        float px = 12.0f;
        while (px > 9.5f && textWidth (sans (px, Weight::regular), v) > (float) getWidth() - 6.0f)
            px -= 0.5f;
        caption (g, v, line.translated (0.0f, 16.0f), juce::Justification::centred, sans (px, Weight::regular),
                 paper ? col::inkDim : col::chalkDim);
    }
}

void Dial::startedDragging()
{
    if (auto* f = faceOf (*this))
        if (f->onGesture)
            f->onGesture();
}

void Dial::readout()
{
    if (! (isMouseOverOrDragging() || isMouseButtonDown()))
        return;
    if (auto* f = faceOf (*this))
        if (f->onReadout && param != nullptr)
            f->onReadout (label + "   " + param->getCurrentValueAsText().toUpperCase());
}

//==============================================================================
Key::Key (const juce::String& word, Style s, Icon i) : juce::Button (word), style (s), icon (i)
{
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

namespace
{
    void drawIcon (juce::Graphics& g, Icon icon, juce::Rectangle<float> r, juce::Colour c)
    {
        g.setColour (c);
        const float x = r.getX(), y = r.getY();
        switch (icon)
        {
            case Icon::play:
            {
                juce::Path p;
                p.addTriangle (x + 2.0f, y + 0.5f, x + 2.0f, y + 13.5f, x + 13.0f, y + 7.0f);
                g.fillPath (p);
                break;
            }
            case Icon::bars:
                for (int i = 0; i < 3; ++i)
                    g.fillRoundedRectangle (x + 0.5f, y + 1.5f + 4.5f * (float) i, 13.0f, 2.4f, 1.2f);
                break;
            case Icon::none: break;
        }
    }

}   // namespace

void litKey (juce::Graphics& g, juce::Rectangle<float> r, float radius, float bloom)
{
    for (int i = 3; i >= 1; --i)
    {
        g.setColour (col::amber.withAlpha (0.09f * bloom));
        g.fillRoundedRectangle (r.expanded ((float) i * 1.6f), radius + (float) i * 1.6f);
    }
    juce::ColourGradient gr (col::amberHi, 0.0f, r.getY(), col::amberLo, 0.0f, r.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r, radius);
    g.setColour (col::amberEdge);
    g.drawRoundedRectangle (r.reduced (0.6f), radius, 1.3f);
}

void darkKey (juce::Graphics& g, juce::Rectangle<float> r, float radius, bool over, bool down)
{
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.2f), radius);
    juce::ColourGradient gr (over ? juce::Colour (0xff5a5d53) : juce::Colour (0xff50534a), 0.0f, r.getY(),
                             down ? juce::Colour (0xff2c2e28) : juce::Colour (0xff373a33), 0.0f, r.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r, radius);
    g.setColour (col::panelEdge.withAlpha (0.95f));
    g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.08f));
    g.fillRect (r.getX() + 3.0f, r.getY() + 1.0f, r.getWidth() - 6.0f, 1.0f);
}

void Key::paintButton (juce::Graphics& g, bool over, bool down)
{
    const bool lit = getToggleState() || down || flashLit > 0.0f;
    const float margin = style == Style::tab ? 6.0f : 4.0f;
    const auto r = getLocalBounds().toFloat().reduced (margin);
    const auto text = getButtonText();

    if (style == Style::tab || style == Style::key)
    {
        const float radius = style == Style::tab ? 6.0f : 5.0f;
        g.setColour (juce::Colours::black.withAlpha (style == Style::tab ? 0.22f : 0.14f));
        g.fillRoundedRectangle (r.translated (0.0f, style == Style::tab ? 1.6f : 1.2f), radius);
        if (lit)
            litKey (g, r, radius, 1.0f);
        else
        {
            juce::ColourGradient gr (over ? col::paperHi.brighter (0.15f) : col::paperHi, 0.0f, r.getY(),
                                     down ? col::paperLo.darker (0.1f) : col::paperLo, 0.0f, r.getBottom(), false);
            g.setGradientFill (gr);
            g.fillRoundedRectangle (r, radius);
            g.setColour (col::ink.withAlpha (style == Style::tab ? col::keyOutline : col::keyOutline * 0.8f));
            g.drawRoundedRectangle (r.reduced (0.5f), radius, 1.1f);
        }

        const auto f = style == Style::tab ? sans (13.0f, Weight::semibold).withExtraKerningFactor (0.05f)
                                           : sans (12.0f, Weight::semibold).withExtraKerningFactor (0.06f);
        const float tw = textWidth (f, text), iw = icon != Icon::none ? 14.0f : 0.0f, gap = icon != Icon::none ? 8.0f : 0.0f;
        float x = r.getCentreX() - (iw + gap + tw) * 0.5f;
        if (icon != Icon::none)
        {
            drawIcon (g, icon, { x, r.getCentreY() - 7.0f, 14.0f, 14.0f }, lit ? col::onAmber : col::ink);
            x += iw + gap;
        }
        caption (g, text, { x, r.getY(), tw + 4.0f, r.getHeight() }, juce::Justification::centredLeft, f, lit ? col::onAmber : col::ink);
        return;
    }

    // panel: a dark cap that lights amber
    if (lit)
    {
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.2f), 4.0f);
        litKey (g, r, 4.0f, 0.8f);
    }
    else
        darkKey (g, r, 4.0f, over, down);
    caption (g, text, r, juce::Justification::centred, sans (11.5f, Weight::semibold).withExtraKerningFactor (0.08f),
             lit ? col::onAmber : col::chalk);
}

//==============================================================================
PresetBar::PresetBar()
{
    setTitle ("Preset");
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void PresetBar::paint (juce::Graphics& g)
{
    const auto f = getLocalBounds().toFloat().reduced (0.0f, 1.0f);
    g.setColour (col::edgeLight);
    g.fillRoundedRectangle (f.translated (0.0f, 1.0f), 7.0f);
    g.setColour (juce::Colour (0xff2c2e28));
    g.fillRoundedRectangle (f, 7.0f);
    juce::ColourGradient fg (juce::Colour (0xff23251f), 0.0f, f.getY(), juce::Colour (0xff3a3d35), 0.0f, f.getBottom(), false);
    g.setGradientFill (fg);
    g.fillRoundedRectangle (f.reduced (1.0f), 6.0f);

    caption (g, "PRESET:", { f.getX() + 14.0f, f.getY(), 72.0f, f.getHeight() }, juce::Justification::centredLeft,
             sans (11.5f, Weight::semibold).withExtraKerningFactor (0.08f), col::chalkDim);

    auto chevron = [&g] (juce::Rectangle<float> r, float dir)
    {
        juce::Path p;
        const auto c = r.getCentre();
        p.startNewSubPath (c.x + 3.5f * dir, c.y - 6.0f);
        p.lineTo (c.x - 3.5f * dir, c.y);
        p.lineTo (c.x + 3.5f * dir, c.y + 6.0f);
        g.setColour (col::chalk);
        g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    };
    chevron (leftArrow(), 1.0f);
    chevron (rightArrow(), -1.0f);

    caption (g, preset, { 104.0f, f.getY(), (float) getWidth() - 104.0f - 36.0f, f.getHeight() }, juce::Justification::centred,
             sans (14.0f, Weight::bold).withExtraKerningFactor (0.04f), col::cream);
}

void PresetBar::mouseUp (const juce::MouseEvent& e)
{
    if (! onStep)
        return;
    if (leftArrow().contains (e.position))
        onStep (-1);
    else if (rightArrow().contains (e.position))
        onStep (1);
}

//==============================================================================
void Readout::show (const juce::String& s)
{
    shown = s;
    repaint();
    startTimer (1400);
}

void Readout::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat();
    const bool idle = shown.isEmpty();
    const auto& text = idle ? idleText : shown;
    float h = 30.0f;
    while (h > 14.0f && textWidth (mono (h).withExtraKerningFactor (0.06f), text) > r.getWidth() - 40.0f)
        h -= 1.0f;
    glowText (g, text, r.reduced (20.0f, 0.0f), juce::Justification::centredLeft, mono (h).withExtraKerningFactor (0.06f),
              idle ? col::teal.withAlpha (0.55f) : col::teal, 1.0f);
    glassOverlay (g, r, 8.0f);
}
}
