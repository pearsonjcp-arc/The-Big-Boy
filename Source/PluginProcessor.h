#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>
#include "StageDSP.h"
#include "PresetManager.h"

namespace ParamIDs
{
    inline constexpr const char* input        = "input";
    inline constexpr const char* stage        = "stage";
    inline constexpr const char* autoGain     = "autogain";
    inline constexpr const char* output       = "output";
    inline constexpr const char* mix          = "mix";
    inline constexpr const char* oversampling = "oversampling";
    inline const char* drive (int stage) { static const char* ids[] = { "drive1", "drive2", "drive3", "drive4" }; return ids[stage]; }
}

class BigBoyProcessor : public juce::AudioProcessor
{
public:
    BigBoyProcessor();
    ~BigBoyProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "The Big Boy"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- A/B --------------------------------------------------------------
    void selectAB (int slot);          // 0 = A, 1 = B
    void copyAToB();
    int  getABSlot() const { return abSlot; }

    // ---- metering (read by the editor) -------------------------------------
    std::array<std::atomic<float>, 2> meterIn  { { 0.0f, 0.0f } };
    std::array<std::atomic<float>, 2> meterOut { { 0.0f, 0.0f } };
    std::atomic<float> autoGainDb { 0.0f };

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void rebuildOversampling (int factorIndex);
    void prepareStage (int s);

    static constexpr int numStages = 4;
    static constexpr int maxCh = 2;

    double sr = 44100.0;
    int blockSize = 512;

    std::array<std::array<StageChannel, maxCh>, numStages> stageCh;
    std::array<Shaper, numStages> shapers, firstShapers;
    std::array<float, numStages> stageDrive {}, stageOut {};

    // one oversampler per stage (so two can run during a crossfade) per factor
    // (1x, 2x, 4x, 8x), all built in prepareToPlay so switching never allocates
    std::array<std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 4>, numStages> osBank;
    int osIndex = -1;

    juce::AudioBuffer<float> dryBuf, wetBuf, tmpBuf;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 8192 };
    int latency = 0;

    int curStage = 1, prevStage = 1;
    float fade = 1.0f, fadeStep = 0.0f;

    juce::SmoothedValue<float> inGain, outGain, mixAmt;
    double envDry = 0.0, envWet = 0.0, envCoef = 0.0;
    double agGain = 1.0, agCoef = 0.0;
    bool agWasOn = false, agPrimed = false;

    int abSlot = 0;
    juce::ValueTree abStates[2];

    std::atomic<float>* pInput = nullptr;
    std::atomic<float>* pStage = nullptr;
    std::atomic<float>* pAuto  = nullptr;
    std::atomic<float>* pOut   = nullptr;
    std::atomic<float>* pMix   = nullptr;
    std::atomic<float>* pOs    = nullptr;
    std::array<std::atomic<float>*, 4> pDrive {};
    std::array<float, 4> driveGainCur { { 1, 1, 1, 1 } }, makeupCur { { 1, 1, 1, 1 } };
    static float makeupDb (int stage, float d);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BigBoyProcessor)
};
