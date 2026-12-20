#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

// Factory presets (built in) + user presets saved as files in
// ~/Library/Audio/Presets/Bleak Audio/The Big Boy/
class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& state);

    juce::StringArray getNames() const;          // factory first, then user
    int  getNumFactory() const { return factory.size(); }
    int  getCurrentIndex() const { return current; }
    juce::String getCurrentName() const;

    void load (int index);
    void next()     { load ((current + 1) % juce::jmax (1, getNames().size())); }
    void previous() { const int n = getNames().size(); load ((current - 1 + n) % juce::jmax (1, n)); }
    bool saveUser (const juce::String& name);
    void setCurrentNameOnly (const juce::String& name);   // used when restoring a session

    static juce::File getUserFolder();

private:
    struct Factory { juce::String name; float input; int stage; bool autoGain; float output; float mix; };
    juce::Array<Factory> factory;
    juce::Array<juce::File> userFiles() const;

    juce::AudioProcessorValueTreeState& apvts;
    int current = 0;
    juce::String currentName { "Default" };
};
