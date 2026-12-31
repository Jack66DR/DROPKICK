#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Factory.h"

namespace
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout()
    {
        using F = juce::AudioParameterFloat;
        using A = juce::AudioParameterFloatAttributes;
        juce::AudioProcessorValueTreeState::ParameterLayout l;
        auto percent = [&l] (const char* id, const char* name, float def)
        {
            l.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), def,
                A().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
                   .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() * 0.01f; })));
        };
        auto shape = [&l] (const char* id, const char* name, float def)
        {
            l.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), def,
                A().withStringFromValueFunction ([] (float v, int) { return v < 0.005f ? juce::String ("ROUND") : v > 0.995f ? juce::String ("RUDE")
                                                                          : juce::String (juce::roundToInt (v * 100.0f)) + " %"; })
                   .withValueFromStringFunction ([] (const juce::String& s) { return s.containsIgnoreCase ("rude") ? 1.0f : s.getFloatValue() * 0.01f; })));
        };
        auto hertz = [&l] (const char* id, const char* name, float lo, float hi, float mid, float def)
        {
            juce::NormalisableRange<float> r (lo, hi);
            r.setSkewForCentre (mid);
            l.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, r, def,
                A().withStringFromValueFunction ([] (float v, int) { return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " HZ" : juce::String (v * 0.001f, 1) + " KHZ"; })
                   .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue() * (s.containsIgnoreCase ("k") ? 1000.0f : 1.0f); })));
        };
        auto decibels = [&l] (const char* id, const char* name)
        {
            l.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (-24.0f, 24.0f), 0.0f,
                A().withStringFromValueFunction ([] (float v, int) { return juce::String (std::abs (v) < 0.05f ? 0.0f : v, 1) + " DB"; })
                   .withValueFromStringFunction ([] (const juce::String& s) { return s.getFloatValue(); })));
        };
        namespace P = ParamIDs;
        const drop::Params d;
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { P::engine, 1 }, "Engine", juce::StringArray { "Divide", "Poly" }, 0));
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { P::range, 1 }, "Range", juce::StringArray { "Bass", "Guitar", "Synth" }, 1));
        percent (P::grip, "Grip", d.grip);
        percent (P::follow, "Follow", d.follow);
        percent (P::sub1, "Sub 1", d.sub1);
        shape (P::shape1, "Sub 1 Shape", d.shape1);
        percent (P::sub2, "Sub 2", d.sub2);
        shape (P::shape2, "Sub 2 Shape", d.shape2);
        percent (P::up, "Up", d.up);
        percent (P::width, "Up Width", d.width);
        hertz (P::tone, "Tone", 60.0f, 6000.0f, 600.0f, d.tone);
        hertz (P::bite, "Bite", 600.0f, 14000.0f, 3500.0f, d.bite);
        percent (P::kick, "Kick", d.kick);
        percent (P::dry, "Dry", d.dry);
        decibels (P::in, "In");
        decibels (P::out, "Out");
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { P::boot, 1 }, "Boot", false));
        return l;
    }
}

DropkickProcessor::DropkickProcessor()
    : juce::AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                             .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undo, "PARAMS", layout())
{
    namespace P = ParamIDs;
    pEngine = raw (P::engine); pRange = raw (P::range); pGrip = raw (P::grip); pFollow = raw (P::follow);
    pSub1 = raw (P::sub1); pShape1 = raw (P::shape1); pSub2 = raw (P::sub2); pShape2 = raw (P::shape2);
    pUp = raw (P::up); pWidth = raw (P::width); pTone = raw (P::tone); pBite = raw (P::bite);
    pKick = raw (P::kick); pDry = raw (P::dry); pIn = raw (P::in); pOut = raw (P::out); pBoot = raw (P::boot);
    presets = std::make_unique<manners::Presets> (apvts, undo, drop::presetSetup());
    engine.prepare (48000.0);
}

bool DropkickProcessor::isBusesLayoutSupported (const BusesLayout& b) const
{
    const auto i = b.getMainInputChannelSet(), o = b.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    return (i == mono && (o == mono || o == stereo)) || (i == stereo && o == stereo);
}

void DropkickProcessor::prepareToPlay (double sampleRate, int block)
{
    engine.prepare (sampleRate);
    spare.assign ((size_t) juce::jmax (block, 64), 0.0f);
    setLatencySamples (0);
}

drop::Params DropkickProcessor::read() const
{
    drop::Params p;
    p.engine = juce::roundToInt (pEngine->load()); p.range = juce::roundToInt (pRange->load());
    p.grip = pGrip->load(); p.follow = pFollow->load();
    p.sub1 = pSub1->load(); p.shape1 = pShape1->load(); p.sub2 = pSub2->load(); p.shape2 = pShape2->load();
    p.up = pUp->load(); p.width = pWidth->load(); p.tone = pTone->load(); p.bite = pBite->load();
    p.kick = pKick->load(); p.dry = pDry->load(); p.inDb = pIn->load(); p.outDb = pOut->load(); p.boot = pBoot->load() > 0.5f;
    return p;
}

void DropkickProcessor::processBlock (juce::AudioBuffer<float>& buf, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buf.getNumSamples(), ins = getTotalNumInputChannels(), outs = getTotalNumOutputChannels();
    const auto p = read();
    if (outs >= 2)
    {
        if (ins < 2)
            buf.copyFrom (1, 0, buf, 0, 0, n);
        engine.process (buf.getWritePointer (0), buf.getWritePointer (1), n, p);
        return;
    }
    // mono: run both sides and fold them, which loses nothing but WIDTH
    auto* l = buf.getWritePointer (0);
    for (int at = 0; at < n;)
    {
        const int m = juce::jmin (n - at, (int) spare.size());
        if (m <= 0) return;
        std::copy (l + at, l + at + m, spare.begin());
        engine.process (l + at, spare.data(), m, p);
        for (int i = 0; i < m; ++i)
            l[at + i] = 0.5f * (l[at + i] + spare[(size_t) i]);
        at += m;
    }
}

void DropkickProcessor::getStateInformation (juce::MemoryBlock& mb)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, mb);
}

void DropkickProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            // BOOT is held by hand, so a song never opens with it stuck down
            if (auto* b = apvts.getParameter (ParamIDs::boot))
                b->setValueNotifyingHost (0.0f);
        }
}

juce::AudioProcessorEditor* DropkickProcessor::createEditor() { return new DropkickEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DropkickProcessor(); }
