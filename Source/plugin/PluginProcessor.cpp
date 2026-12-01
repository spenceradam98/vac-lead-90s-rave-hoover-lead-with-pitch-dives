#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace juce;

namespace vl
{
AudioProcessorValueTreeState::ParameterLayout VacLeadProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
    {
        const auto& d = defs[i];
        const ParameterID pid { d.id, 1 };
        switch (d.kind)
        {
            case Kind::Bool:
                p.push_back (std::make_unique<AudioParameterBool> (pid, d.name, d.def > 0.5f));
                break;
            case Kind::Choice:
                p.push_back (std::make_unique<AudioParameterChoice> (pid, d.name, StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
                break;
            case Kind::Int:
            {
                const auto attrs = AudioParameterIntAttributes().withStringFromValueFunction ([i] (int v, int) { return String (formatValue (i, (float) v)); });
                p.push_back (std::make_unique<AudioParameterInt> (pid, d.name, (int) d.min, (int) d.max, (int) d.def, attrs));
                break;
            }
            case Kind::Float:
            default:
            {
                NormalisableRange<float> range (d.min, d.max);
                if (d.centre > d.min && d.centre < d.max) range.setSkewForCentre (d.centre);
                const auto attrs = AudioParameterFloatAttributes()
                                       .withStringFromValueFunction ([i] (float v, int) { return String (formatValue (i, v)); });
                p.push_back (std::make_unique<AudioParameterFloat> (pid, d.name, range, d.def, attrs));
                break;
            }
        }
    }
    return { p.begin(), p.end() };
}

VacLeadProcessor::VacLeadProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "VacLead", createLayout())
{
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue (defs[i].id);
    events.reserve (1024);
    loadFactoryPreset (0);
}

bool VacLeadProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::mono() || out == AudioChannelSet::stereo();
}

void VacLeadProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    monoScratch.assign ((size_t) jmax (1, samplesPerBlock), 0.0f);
    engine.setParams (currentValues());
    keyboardState.reset();
}

std::array<float, NumParams> VacLeadProcessor::currentValues() const
{
    std::array<float, NumParams> v {};
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = raw[(size_t) i]->load();
    return v;
}

void VacLeadProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    events.clear();
    for (const auto meta : midi)
    {
        const auto* d = meta.data;
        if (meta.numBytes < 1 || events.size() == events.capacity()) continue;
        MidiEvent e;
        e.offset = jlimit (0, jmax (0, n - 1), meta.samplePosition);
        e.status = d[0];
        e.d1 = meta.numBytes > 1 ? d[1] : 0;
        e.d2 = meta.numBytes > 2 ? d[2] : 0;
        events.push_back (e);
    }
    midi.clear();

    engine.setParams (currentValues());
    float* L = buffer.getWritePointer (0);
    if (buffer.getNumChannels() > 1)
        engine.process (L, buffer.getWritePointer (1), n, events.data(), (int) events.size());
    else
    {   // mono output: render stereo into a scratch channel, then fold down
        if ((int) monoScratch.size() < n) monoScratch.resize ((size_t) n);   // only if the host exceeds its block size
        engine.process (L, monoScratch.data(), n, events.data(), (int) events.size());
        FloatVectorOperations::add (L, monoScratch.data(), n);
        FloatVectorOperations::multiply (L, 0.5f, n);
    }
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
}

AudioProcessorEditor* VacLeadProcessor::createEditor() { return new VacLeadEditor (*this); }

// ---------------------------------------------------------------- presets
const String VacLeadProcessor::getProgramName (int index)
{
    const auto& list = factoryPresets();
    return index >= 0 && index < (int) list.size() ? String (list[(size_t) index].name) : String();
}

void VacLeadProcessor::applyValues (const std::array<float, NumParams>& v)
{
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (auto* p = apvts.getParameter (defs[i].id))
            p->setValueNotifyingHost (p->convertTo0to1 (v[(size_t) i]));
}

void VacLeadProcessor::loadFactoryPreset (int index)
{
    const auto& list = factoryPresets();
    index = jlimit (0, (int) list.size() - 1, index);
    applyValues (presetValues (index));
    currentProgram = index;
    presetName = list[(size_t) index].name;
}

File VacLeadProcessor::userPresetFolder()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Vac Lead").getChildFile ("Presets");
}

Array<File> VacLeadProcessor::userPresets() const
{
    auto files = userPresetFolder().findChildFiles (File::findFiles, false, "*.vlpreset");
    files.sort();
    return files;
}

bool VacLeadProcessor::saveUserPreset (const String& name)
{
    const auto clean = File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    XmlElement xml ("VacLeadPreset");
    xml.setAttribute ("name", name.trim());
    const auto v = currentValues();
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
    {
        auto* e = xml.createNewChildElement ("param");
        e->setAttribute ("id", defs[i].id);
        e->setAttribute ("value", v[(size_t) i]);
    }
    userPresetFolder().createDirectory();
    if (! xml.writeTo (userPresetFolder().getChildFile (clean + ".vlpreset"))) return false;
    presetName = name.trim();
    currentProgram = -1;
    return true;
}

bool VacLeadProcessor::loadUserPreset (const File& f)
{
    auto xml = XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("VacLeadPreset")) return false;
    auto v = defaultValues();   // anything a preset leaves out goes back to its default
    for (auto* e : xml->getChildWithTagNameIterator ("param"))
    {
        const int idx = paramIndex (e->getStringAttribute ("id").toRawUTF8());
        if (idx >= 0)
        {
            const auto& d = paramDefs()[idx];
            v[(size_t) idx] = jlimit (d.min, d.max, (float) e->getDoubleAttribute ("value", v[(size_t) idx]));
        }
    }
    applyValues (v);
    presetName = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
    currentProgram = -1;
    return true;
}

void VacLeadProcessor::stepPreset (int delta)
{
    // walk factory presets, then user presets, wrapping around
    const int nf = (int) factoryPresets().size();
    const auto users = userPresets();
    const int total = nf + users.size();
    int cur = currentProgram;
    if (cur < 0)
    {
        cur = nf;
        for (int i = 0; i < users.size(); ++i) if (users[i].getFileNameWithoutExtension() == presetName) cur = nf + i;
    }
    const int next = ((cur + delta) % total + total) % total;
    if (next < nf) loadFactoryPreset (next);
    else loadUserPreset (users[next - nf]);
}

// ---------------------------------------------------------------- state
void VacLeadProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("theme", themeIndex, nullptr);
    state.setProperty ("uiScale", uiScale, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void VacLeadProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto tree = ValueTree::fromXml (*xml);
    currentProgram = tree.getProperty ("program", 0);
    presetName = tree.getProperty ("presetName", presetName).toString();
    themeIndex = tree.getProperty ("theme", 0);
    uiScale = (float) (double) tree.getProperty ("uiScale", 1.0);
    apvts.replaceState (tree);
}
} // namespace vl

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new vl::VacLeadProcessor(); }
