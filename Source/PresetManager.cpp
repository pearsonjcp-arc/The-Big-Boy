#include "PresetManager.h"

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s) : apvts (s)
{
    //               name               input stage AG    output mix
    factory.add ({ "Default",           0.0f, 1, true,   0.0f, 100.0f });
    factory.add ({ "Clean Sparkle",     2.0f, 0, true,   0.0f, 100.0f });
    factory.add ({ "Warm Rhythm",       4.0f, 1, true,   0.0f, 100.0f });
    factory.add ({ "Crunch Lead",       3.0f, 2, true,   1.0f, 100.0f });
    factory.add ({ "Full Filth",        0.0f, 3, true,   0.0f, 100.0f });
    factory.add ({ "Parallel Filth",    6.0f, 3, true,   0.0f,  40.0f });
    factory.add ({ "Bus Warmth",       -4.0f, 0, true,   0.0f,  60.0f });
    factory.add ({ "Drum Smash",        8.0f, 2, true,  -1.0f,  50.0f });
}

juce::File PresetManager::getUserFolder()
{
   #if JUCE_MAC
    auto base = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Presets");
   #else
    auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
   #endif
    return base.getChildFile ("Bleak Audio").getChildFile ("The Big Boy");
}

juce::Array<juce::File> PresetManager::userFiles() const
{
    auto files = getUserFolder().findChildFiles (juce::File::findFiles, false, "*.bbpreset");
    files.sort();
    return files;
}

juce::StringArray PresetManager::getNames() const
{
    juce::StringArray n;
    for (auto& f : factory) n.add (f.name);
    for (auto& f : userFiles()) n.add (f.getFileNameWithoutExtension());
    return n;
}

juce::String PresetManager::getCurrentName() const { return currentName; }

void PresetManager::setCurrentNameOnly (const juce::String& name)
{
    currentName = name;
    current = juce::jmax (0, getNames().indexOf (name));
}

static void setParam (juce::AudioProcessorValueTreeState& s, const char* id, float plainValue)
{
    if (auto* p = s.getParameter (id))
        p->setValueNotifyingHost (p->convertTo0to1 (plainValue));
}

void PresetManager::load (int index)
{
    const auto names = getNames();
    if (! juce::isPositiveAndBelow (index, names.size())) return;

    if (index < factory.size())
    {
        const auto& f = factory.getReference (index);
        setParam (apvts, "input",    f.input);
        setParam (apvts, "stage",    (float) f.stage);
        setParam (apvts, "autogain", f.autoGain ? 1.0f : 0.0f);
        setParam (apvts, "output",   f.output);
        setParam (apvts, "mix",      f.mix);
        for (auto* id : { "drive1", "drive2", "drive3", "drive4" }) setParam (apvts, id, 0.0f);
    }
    else
    {
        const auto file = userFiles()[index - factory.size()];
        if (auto xml = juce::XmlDocument::parse (file))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            for (auto* id : { "input", "stage", "autogain", "output", "mix", "drive1", "drive2", "drive3", "drive4" })
            {
                auto child = tree.getChildWithProperty ("id", id);
                if (child.isValid()) setParam (apvts, id, (float) child.getProperty ("value"));
            }
        }
    }
    current = index;
    currentName = names[index];
}

bool PresetManager::saveUser (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty()) return false;
    auto folder = getUserFolder();
    folder.createDirectory();
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
    {
        auto file = folder.getChildFile (name + ".bbpreset");
        if (xml->writeTo (file))
        {
            currentName = name;
            current = getNames().indexOf (name);
            return true;
        }
    }
    return false;
}
