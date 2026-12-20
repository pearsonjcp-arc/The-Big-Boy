#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// ---------------------------------------------------------------------------
namespace BB
{
    const juce::Colour bg        { 0xff1b1a18 };
    const juce::Colour bar       { 0xff141311 };
    const juce::Colour edge      { 0xff3a3733 };
    const juce::Colour btn       { 0xff1f1e1b };
    const juce::Colour btnOn     { 0xff36322c };
    const juce::Colour text      { 0xffe2dacb };
    const juce::Colour textDim   { 0xff9e9684 };
    const juce::Colour textOff   { 0xff8e8676 };
    const juce::Colour amber     { 0xfff2a93b };
    const juce::Colour amberDim  { 0xff4a3a22 };
    const juce::Colour readout   { 0xfff4c47c };
    const juce::Colour ivory     { 0xffefe6d2 };

    juce::Font font (float height, bool semibold = true);
}

class BigBoyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    BigBoyLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return BB::font (17.0f, false); }
    juce::Font getPopupMenuFont() override { return BB::font (17.0f, false); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return BB::font (16.0f); }
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

private:
    juce::Image knobFace (int diameter);
    juce::Image knobSkirt (int diameter);
    std::map<int, juce::Image> faces, skirts;
};

enum class ArcMode { none, fromStart, fromCentre };

class Knob : public juce::Slider
{
public:
    Knob (int ticks, ArcMode arc) : juce::Slider (juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox),
                                    numTicks (ticks), arcMode (arc)
    {
        setMouseDragSensitivity (220);
        setVelocityBasedMode (false);
    }
    int numTicks;
    ArcMode arcMode;
};

// Stage knob: drag or click to step through the four voices
class StageKnob : public Knob
{
public:
    StageKnob() : Knob (4, ArcMode::none) {}
    void mouseDown (const juce::MouseEvent& e) override { dragged = false; Knob::mouseDown (e); }
    void mouseDrag (const juce::MouseEvent& e) override { if (e.getDistanceFromDragStart() > 3) dragged = true; Knob::mouseDrag (e); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        Knob::mouseUp (e);
        if (! dragged) setValue (std::fmod (getValue() + 1.0, 4.0), juce::sendNotificationSync);
    }
private:
    bool dragged = false;
};

class StageLed : public juce::Button
{
public:
    StageLed (const juce::String& num, const juce::String& name) : juce::Button (name), numeral (num) {}
    void paintButton (juce::Graphics&, bool over, bool down) override;
    bool lit = false;
    juce::String numeral;
};

class AutoGainButton : public juce::ToggleButton
{
public:
    AutoGainButton() { setClickingTogglesState (true); setTitle ("Auto gain"); }
    void paintButton (juce::Graphics&, bool over, bool down) override;
};

class LevelMeter : public juce::Component
{
public:
    void paint (juce::Graphics&) override;
    void update (float l, float r);   // linear peaks since last call
    float level[2] { -90, -90 }, peak[2] { -90, -90 }, held[2] { -90, -90 };
    int holdCount[2] { 0, 0 };
private:
    static float pos (float db) { return juce::jlimit (0.0f, 1.0f, (db + 60.0f) / 66.0f); }
};

// Bleak Audio about / help card, shown over the panel
class AboutOverlay : public juce::Component
{
public:
    AboutOverlay();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { setVisible (false); }
private:
    juce::Image logo;
};

// ---------------------------------------------------------------------------
// Everything is laid out on a 1280 x 820 panel and scaled to the window.
class BigBoyPanel : public juce::Component, private juce::Timer
{
public:
    explicit BigBoyPanel (BigBoyProcessor&);
    ~BigBoyPanel() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void refreshPresetBox();
    void attachDriveToStage (int stage);
    void drawValveBay (juce::Graphics&, juce::Rectangle<float>);
    void drawControlPlate (juce::Graphics&);
    void showSaveDialog();
    void showHelp();

    BigBoyProcessor& proc;
    BigBoyLookAndFeel lnf;

    Knob input { 11, ArcMode::fromCentre }, output { 11, ArcMode::fromCentre },
         drive { 11, ArcMode::fromCentre }, mix { 11, ArcMode::fromStart };
    StageKnob stage;
    juce::OwnedArray<StageLed> leds;
    AutoGainButton autoGain;
    LevelMeter meter;
    AboutOverlay about;
    juce::Image wordmark, grain;

    juce::TextButton prevBtn { juce::String::fromUTF8 ("\xe2\x86\x90") }, nextBtn { juce::String::fromUTF8 ("\xe2\x86\x92") },
                     saveBtn { "SAVE" }, aBtn { "A" }, bBtn { "B" }, copyBtn { juce::String::fromUTF8 ("A \xe2\x86\x92 B") },
                     helpBtn { "?" }, meterInBtn { "IN" }, meterOutBtn { "OUT" };
    juce::ComboBox presetBox, osBox;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    std::unique_ptr<SA> inAtt, outAtt, mixAtt, stageAtt, driveAtt;
    std::unique_ptr<BA> agAtt;
    std::unique_ptr<CA> osAtt;

    bool meterShowsOut = true;
    float valveGlow[4] { 0, 1, 0, 0 };
    int currentStage = 1, driveStage = -1;
    juce::String lastPresetName;
};

class BigBoyEditor : public juce::AudioProcessorEditor
{
public:
    explicit BigBoyEditor (BigBoyProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
private:
    BigBoyPanel panel;
    static constexpr int W = 1280, H = 820;
};
