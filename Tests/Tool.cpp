// DROPKICK_Tool
//   snapshot <out.png> [look]    the editor as a PNG, for a layout check
//   render <out.wav> <preset>    a riff and two chords through a factory preset
//   presets                      load, undo, save, recall, state
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static void setParam (DropkickProcessor& p, const char* id, float v) { if (auto* q = p.apvts.getParameter (id)) q->setValueNotifyingHost (q->convertTo0to1 (v)); }
static float real (DropkickProcessor& p, const char* id) { auto* q = p.apvts.getParameter (id); return q->convertFrom0to1 (q->getValue()); }

static float string (double hz, double u)
{
    if (u < 0) return 0;
    double v = 0;
    for (int h = 1; h <= 10; ++h) v += std::sin (juce::MathConstants<double>::twoPi * hz * h * u + h) / h * std::exp (-u * (0.8 + 0.4 * h));
    return (float) (v * juce::jmin (1.0, u * 1200.0));
}
static void riff (juce::AudioBuffer<float>& b, juce::int64 at, double sr)
{
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const double t = (double) (at + i) / sr, bar = std::fmod (t, 6.0);
        const double notes[] = { 82.4, 98.0, 110.0, 82.4, 146.8, 130.8, 110.0, 98.0 };
        float v = 0;
        if (bar < 4.0) { const int k = (int) (bar * 2); v = 0.26f * string (notes[k], bar - k * 0.5); }
        else { const double u = std::fmod (bar, 1.0); for (double f : { 110.0, 164.8, 220.0, 277.2 }) v += 0.1f * string (bar < 5.0 ? f : f * 0.8909, u); }
        b.setSample (0, i, v); b.setSample (1, i, v);
    }
}
static bool pick (DropkickProcessor& p, const juce::String& name)
{
    for (int i = 0; i < (int) p.presets->factory().size(); ++i)
        if (p.presets->factory()[(size_t) i].name.retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZ").equalsIgnoreCase (name.removeCharacters ("_ '"))) { p.presets->loadFactory (i); return true; }
    return false;
}

int main (int argc, char** argv)
{
    const juce::StringArray a (argv + 1, argc - 1);
    juce::ScopedJuceInitialiser_GUI gui;
    DropkickProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    const auto cwd = juce::File::getCurrentWorkingDirectory();

    if (a[0] == "render" || a[0] == "levels")
    {
        juce::StringArray names;
        if (a[0] == "render") names.add (a[2]); else for (auto& f : proc.presets->factory()) names.add (f.name);
        for (auto& n : names)
        {
            if (! pick (proc, n)) return 1;
            proc.prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> all (2, 48000 * 12);
            for (int s = 0; s + 512 <= all.getNumSamples(); s += 512)
            {
                riff (buf, s, 48000.0); proc.processBlock (buf, midi);
                for (int c = 0; c < 2; ++c) all.copyFrom (c, s, buf, c, 0, 512);
            }
            std::printf ("%-24s peak %6.1f dB   rms %6.1f dB\n", n.toRawUTF8(), juce::Decibels::gainToDecibels (all.getMagnitude (0, all.getNumSamples())),
                         juce::Decibels::gainToDecibels (all.getRMSLevel (0, 0, all.getNumSamples())));
            if (a[0] == "render")
            {
                const auto f = cwd.getChildFile (a[1]); f.deleteFile();
                juce::WavAudioFormat wav; std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (f.createOutputStream().release(), 48000.0, 2, 24, {}, 0));
                w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
            }
        }
        return 0;
    }
    if (a[0] == "snapshot")
    {
        const auto look = a.size() > 2 ? a[2] : juce::String ("face");
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        auto* e = dynamic_cast<DropkickEditor*> (ed.get());
        ed->setSize (drop::ui::kFaceW, drop::ui::kFaceH);
        pick (proc, look);
        if (look == "boot") setParam (proc, ParamIDs::boot, 1.0f);
        for (int b = 0; b < 218 && look != "idle"; ++b) { riff (buf, b * 512, 48000.0); proc.processBlock (buf, midi); if (b % 3 == 0) e->pump(); }
        for (int k = 0; k < 40 && look == "idle"; ++k) e->pump();
        using Page = manners::MenuCard::Page;
        if (look == "menu") e->openMenu (Page::main);
        if (look == "load") e->openMenu (Page::load);
        if (look != "readout") for (int k = 0; k < 50; ++k) e->pump(); else e->previewReadout ("SUB 1 SHAPE   RUDE");
        const auto f = cwd.getChildFile (a[1]); f.deleteFile();
        juce::FileOutputStream os (f);
        juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds()), os);
        return 0;
    }
    if (a[0] == "presets")
    {
        int fails = 0;
        auto check = [&fails] (bool ok, const char* w) { std::printf ("  [%s] %s\n", ok ? "PASS" : "FAIL", w); fails += ! ok; };
        auto settle = [] { juce::MessageManager::getInstance()->runDispatchLoopUntil (300); };
        auto near = [] (float x, float y) { return std::abs (x - y) < 0.01f; };
        auto& ps = *proc.presets;
        settle(); check (pick (proc, "PURPLE FUZZ") && near (real (proc, ParamIDs::up), 0.95f), "factory preset loads"); settle();
        ps.undo.undo(); settle(); check (near (real (proc, ParamIDs::up), 0.0f), "undo"); ps.undo.redo(); settle(); check (near (real (proc, ParamIDs::up), 0.95f), "redo");
        check (ps.save ("TOOL CHECK"), "save"); ps.init(); settle(); check (near (real (proc, ParamIDs::up), 0.0f), "init");
        const auto f = ps.folder().getChildFile ("TOOL CHECK.manners"); check (ps.loadFile (f) && near (real (proc, ParamIDs::up), 0.95f), "load it back"); f.deleteFile();
        setParam (proc, ParamIDs::boot, 1.0f); juce::MemoryBlock mb; proc.getStateInformation (mb);
        DropkickProcessor other; other.setStateInformation (mb.getData(), (int) mb.getSize()); settle();
        check (near (real (other, ParamIDs::up), 0.95f) && near (real (other, ParamIDs::engine), 0.0f), "a song brings the settings back");
        check (real (other, ParamIDs::boot) < 0.5f, "but not a stuck BOOT");
        ps.randomise(); check (ps.currentName() == "RANDOMISED", "randomise");
        for (int ins : { 1 }) for (int outs : { 1, 2 })
        {
            DropkickProcessor m; juce::AudioProcessor::BusesLayout l; l.inputBuses.add (juce::AudioChannelSet::canonicalChannelSet (ins)); l.outputBuses.add (juce::AudioChannelSet::canonicalChannelSet (outs));
            const bool ok = m.setBusesLayout (l); m.prepareToPlay (48000, 512); juce::AudioBuffer<float> b (outs, 512); float pk = 0;
            for (int k = 0; k < 40 && ok; ++k) { b.clear(); for (int i = 0; i < 512; ++i) b.setSample (0, i, 0.3f * std::sin (0.0144f * (float) (k * 512 + i))); m.processBlock (b, midi); pk = b.getMagnitude (outs - 1, 0, 512); }
            check (ok && pk > 0.2f, outs == 1 ? "mono in, mono out" : "mono in, stereo out");
        }
        return fails;
    }
    return 2;
}
