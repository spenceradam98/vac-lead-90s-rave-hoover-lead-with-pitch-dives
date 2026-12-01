#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Engine.h"
#include "Presets.h"

namespace vl
{
class VacLeadProcessor : public juce::AudioProcessor
{
public:
    VacLeadProcessor();
    ~VacLeadProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return (int) factoryPresets().size(); }
    int getCurrentProgram() override { return juce::jmax (0, currentProgram); }
    void setCurrentProgram (int index) override { loadFactoryPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- presets (factory + user files)
    void loadFactoryPreset (int index);
    bool loadUserPreset (const juce::File&);
    bool saveUserPreset (const juce::String& name);
    juce::Array<juce::File> userPresets() const;
    static juce::File userPresetFolder();
    juce::String getPresetName() const { return presetName; }
    void stepPreset (int delta);

    // ---- UI state saved with the session
    int themeIndex = 0;
    float uiScale = 1.0f;

    const Engine& getEngine() const { return engine; }
    std::array<float, NumParams> currentValues() const;
    juce::MidiKeyboardState keyboardState;   // the editor's on-screen keyboard plays through this
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void applyValues (const std::array<float, NumParams>&);

    Engine engine;
    std::array<std::atomic<float>*, NumParams> raw {};
    std::vector<MidiEvent> events;
    std::vector<float> monoScratch;
    int currentProgram = 0;
    juce::String presetName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VacLeadProcessor)
};
} // namespace vl
