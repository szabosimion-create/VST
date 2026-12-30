#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Synth.h"
#include "FX.h"
#include "Texture.h"
#include "Presets.h"
#include <map>
#include <string>

class BlantoProcessor : public juce::AudioProcessor
{
public:
    BlantoProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Blanto Wave"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return bw::kNumPresets; }
    int getCurrentProgram() override { return juce::jmax (0, current.load()); }
    void setCurrentProgram (int i) override { if (i != current.load()) loadPreset (i); }
    const juce::String getProgramName (int i) override { return bw::kPresets[juce::jlimit (0, bw::kNumPresets - 1, i)].name; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    void loadPreset (int);
    bool saveUserPreset (const juce::File&);
    bool loadUserPreset (const juce::File&);
    static juce::File userFolder();

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> current { 0 };
    juce::String presetName { "Init" };
    juce::MidiKeyboardState keys;
    std::atomic<float> meter { 0.0f };
    static constexpr int kScope = 2048;
    std::array<std::atomic<float>, kScope> scope {};
    std::atomic<int> scopePos { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    float p (const char* id) const;
    bw::Settings settings() const;
    bw::FxSettings fx() const;
    bw::Engine engine;
    bw::FxChain chain;
    bw::Texture texture;
    bw::Halfband decL, decR;
    std::vector<float> osL, osR;
    double bpm = 140.0;
    std::atomic<bool> flush { false };
    std::map<std::string, std::atomic<float>*, std::less<>> raw;
};
