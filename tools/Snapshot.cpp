// Renders the editor to PNGs (one per theme) for the docs, smoke-tests the processor
// (state round trip, user preset save and load, every factory program), and, if paths to
// built VST3 bundles are given, loads each one like a host would and plays a note.
#include "../Source/plugin/PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const juce::String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); if (! ok) ++failures; };

    vl::VacLeadProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    check (proc.getNumPrograms() == 16, "16 factory programs");
    proc.setCurrentProgram (0);   // Vacuum Hoover
    check (proc.getPresetName() == "Vacuum Hoover", "program 0 loads " + proc.getPresetName());

    // hold a chord's top note so the scope and the dive marker show something
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    double peak = 0;
    for (int b = 0; b < 30; ++b)
    {
        midi.clear();
        if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 62, (juce::uint8) 110), 0);
        if (b == 24) midi.addEvent (juce::MidiMessage::noteOn (1, 69, (juce::uint8) 110), 100);
        proc.processBlock (buf, midi);
        peak = juce::jmax (peak, (double) buf.getMagnitude (0, 512));
    }
    check (peak > 0.05, "plays a note (peak " + juce::String (peak, 3) + ")");

    for (int t = 0; t < (int) vl::themes().size(); ++t)
    {
        proc.themeIndex = t;
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        ed->setSize (vl::VacLeadContent::W, vl::VacLeadContent::H);
        if (auto* e = dynamic_cast<vl::VacLeadEditor*> (ed.get())) e->getContent().refreshNow();
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto name = vl::themes()[(size_t) t].name.toLowerCase().replaceCharacter (' ', '-');
        juce::FileOutputStream os (outDir.getChildFile ("theme-" + name + ".png"));
        os.setPosition (0); os.truncate();
        juce::PNGImageFormat().writeImageToStream (img, os);
    }
    proc.themeIndex = 0;

    // state round trip
    {
        proc.setCurrentProgram (9);   // Acid Vac
        if (auto* p = proc.apvts.getParameter ("dive")) p->setValueNotifyingHost (p->convertTo0to1 (-17.0f));
        proc.themeIndex = 2;
        juce::MemoryBlock state;
        proc.getStateInformation (state);
        vl::VacLeadProcessor p2;
        p2.setStateInformation (state.getData(), (int) state.getSize());
        check (std::abs (p2.apvts.getRawParameterValue ("dive")->load() + 17.0f) < 0.05f, "edited parameter restored");
        check (std::abs (p2.apvts.getRawParameterValue ("cutoff")->load() - proc.apvts.getRawParameterValue ("cutoff")->load()) < 0.5f, "preset parameter restored");
        check (p2.getPresetName() == "Acid Vac" && p2.themeIndex == 2, "preset name and theme restored");
    }

    // user preset save / load (in a temp app-data folder would be nicer; use a unique name and clean up)
    {
        const juce::String name = "zz snapshot test " + juce::String (juce::Random::getSystemRandom().nextInt (100000));
        if (auto* p = proc.apvts.getParameter ("noise")) p->setValueNotifyingHost (p->convertTo0to1 (0.77f));
        check (proc.saveUserPreset (name), "user preset saved");
        proc.setCurrentProgram (0);
        const auto f = vl::VacLeadProcessor::userPresetFolder().getChildFile (name + ".vlpreset");
        check (proc.loadUserPreset (f), "user preset loaded");
        check (std::abs (proc.apvts.getRawParameterValue ("noise")->load() - 0.77f) < 0.01f, "user preset value back");
        f.deleteFile();
    }

    // every factory program renders finite audio through the processor
    for (int i = 0; i < proc.getNumPrograms(); ++i)
    {
        proc.setCurrentProgram (i);
        bool finite = true; double pk = 0;
        for (int b = 0; b < 60; ++b)
        {
            midi.clear();
            if (b == 0) { midi.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 100), 0); midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 10); }
            if (b == 40) midi.addEvent (juce::MidiMessage::allNotesOff (1), 0);
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) for (int s = 0; s < 512; ++s) finite = finite && std::isfinite (buf.getSample (c, s));
            pk = juce::jmax (pk, (double) buf.getMagnitude (0, 512));
        }
        check (finite && pk > 0.01 && pk < 2.5, proc.getProgramName (i) + " (peak " + juce::String (pk, 2) + ")");
    }

    juce::VST3PluginFormat vst3;
    for (int i = 2; i < argc; ++i)
    {
        juce::OwnedArray<juce::PluginDescription> found;
        vst3.findAllTypesForFile (found, argv[i]);
        check (found.size() == 1, "found plugin in " + juce::String (argv[i]));
        if (found.isEmpty()) continue;
        juce::String err;
        auto inst = vst3.createInstanceFromDescription (*found[0], 48000.0, 512, err);
        check (inst != nullptr, "instantiated " + found[0]->name + " " + err);
        if (inst == nullptr) continue;
        std::printf ("      %s: instrument=%d outputs=%d midiIn=%d params=%d\n", found[0]->name.toRawUTF8(), (int) found[0]->isInstrument,
                     inst->getTotalNumOutputChannels(), (int) inst->acceptsMidi(), (int) inst->getParameters().size());
        inst->prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> b (juce::jmax (2, inst->getTotalNumOutputChannels()), 512);
        juce::MidiBuffer m;
        double pk = 0;
        for (int k = 0; k < 60; ++k)
        {
            b.clear();
            m.clear();
            if (k == 0) m.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 100), 0);
            inst->processBlock (b, m);
            pk = juce::jmax (pk, (double) b.getMagnitude (0, 512));
        }
        check (pk > 0.01, found[0]->name + " makes sound (peak " + juce::String (pk, 3) + ")");
        std::unique_ptr<juce::AudioProcessorEditor> ed (inst->createEditorIfNeeded());
        check (ed != nullptr, "editor opens");
        ed.reset();
        inst->releaseResources();
    }
    return failures == 0 ? 0 : 1;
}
