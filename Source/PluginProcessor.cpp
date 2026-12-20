#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorValueTreeState::ParameterLayout BigBoyProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto dbAttr = AudioParameterFloatAttributes().withLabel ("dB")
        .withStringFromValueFunction ([] (float v, int) { return (v > 0 ? "+" : "") + String (v, 1) + " dB"; });

    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::input, 1 }, "Input",
                                                  NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, dbAttr));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::stage, 1 }, "Stage",
                                                   StringArray { "I Clean", "II Warm", "III Crunch", "IV Filth" }, 1));
    l.add (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::autoGain, 1 }, "Auto Gain", true));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::output, 1 }, "Output",
                                                  NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f, dbAttr));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::mix, 1 }, "Mix",
                                                  NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
                                                  AudioParameterFloatAttributes().withLabel ("%")
                                                      .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + "%"; })));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::oversampling, 1 }, "Oversampling",
                                                   StringArray { "1x", "2x", "4x", "8x" }, 1));
    // one Drive per stage: -1..+1, noon (0) = the stage as matched to the references.
    // Shown as 0-10 with 5 at noon.
    const char* names[] = { "Drive I", "Drive II", "Drive III", "Drive IV" };
    for (int i = 0; i < 4; ++i)
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::drive (i), 1 }, names[i],
                                                      NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.0f,
                                                      AudioParameterFloatAttributes()
                                                          .withStringFromValueFunction ([] (float v, int) { return String ((v + 1.0f) * 5.0f, 1); })
                                                          .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue() / 5.0f - 1.0f; })));
    return l;
}

BigBoyProcessor::BigBoyProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "BigBoy", createLayout()),
      presets (apvts)
{
    pInput = apvts.getRawParameterValue (ParamIDs::input);
    pStage = apvts.getRawParameterValue (ParamIDs::stage);
    pAuto  = apvts.getRawParameterValue (ParamIDs::autoGain);
    pOut   = apvts.getRawParameterValue (ParamIDs::output);
    pMix   = apvts.getRawParameterValue (ParamIDs::mix);
    pOs    = apvts.getRawParameterValue (ParamIDs::oversampling);
    for (int i = 0; i < 4; ++i) pDrive[(size_t) i] = apvts.getRawParameterValue (ParamIDs::drive (i));

    abStates[0] = apvts.copyState();
    abStates[1] = apvts.copyState();
}

float BigBoyProcessor::makeupDb (int s, float d)
{
    auto poly = [&] (float x) { float y = 0; for (float c : kDrive[s].makeup) y = y * x + c; return y; };
    return poly (d) - poly (0.0f);   // exactly 0 dB at noon
}

bool BigBoyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    const bool inOk  = in  == juce::AudioChannelSet::mono() || in  == juce::AudioChannelSet::stereo();
    const bool outOk = out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
    return inOk && outOk && in.size() <= out.size();   // mono, stereo, mono->stereo
}

void BigBoyProcessor::prepareStage (int s)
{
    for (auto& ch : stageCh[(size_t) s])
    {
        ch.prepare (kStages[s], sr);
        ch.reset();
    }
    shapers[(size_t) s].set (kStages[s]);
    {
        StageParams first = kStages[s];
        first.limitPos = kStages[s].limit1Pos; first.limitNeg = kStages[s].limit1Neg;
        first.hardPos = first.hardNeg = kStages[s].hard1; first.even = 0.0f; first.bias = kStages[s].bias1;
        firstShapers[(size_t) s].set (first);
    }
    if (osIndex >= 0)
        for (auto& ch : stageCh[(size_t) s]) ch.prepareInterstage (kStages[s], sr * (1 << osIndex));
    stageDrive[(size_t) s] = kStages[s].drive;
    stageOut[(size_t) s]   = juce::Decibels::decibelsToGain (kStages[s].outDb);
}

void BigBoyProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    blockSize = juce::jmax (16, samplesPerBlock);

    auto& bank = osBank;
    for (int s = 0; s < numStages; ++s)
    {
        prepareStage (s);
        for (int f = 0; f < 4; ++f)
        {
            bank[(size_t) s][(size_t) f] = std::make_unique<juce::dsp::Oversampling<float>> (
                maxCh, (size_t) f, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
            bank[(size_t) s][(size_t) f]->initProcessing ((size_t) blockSize);
        }
    }

    dryBuf.setSize (maxCh, blockSize);
    wetBuf.setSize (maxCh, blockSize);
    tmpBuf.setSize (maxCh, blockSize);

    dryDelay.prepare ({ sr, (juce::uint32) blockSize, (juce::uint32) maxCh });
    dryDelay.reset();

    inGain.reset (sr, 0.03);  outGain.reset (sr, 0.03);  mixAmt.reset (sr, 0.03);
    inGain.setCurrentAndTargetValue  (juce::Decibels::decibelsToGain (pInput->load()));
    outGain.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    mixAmt.setCurrentAndTargetValue  (pMix->load() / 100.0f);

    envCoef = 1.0 - std::exp (-1.0 / (0.30 * sr));   // 300 ms loudness window
    agCoef  = 1.0 - std::exp (-1.0 / (0.15 * sr));   // gain follows in ~150 ms
    envDry = envWet = 0.0;
    agGain = 1.0;
    agPrimed = false;

    for (int i = 0; i < 4; ++i)
    {
        const float d = pDrive[(size_t) i]->load();
        driveGainCur[(size_t) i] = juce::Decibels::decibelsToGain (d < 0.0f ? d * kDrive[i].downDb : d * kDrive[i].upDb);
        makeupCur[(size_t) i] = juce::Decibels::decibelsToGain (makeupDb (i, d));
    }
    curStage = prevStage = (int) pStage->load();
    fade = 1.0f;
    fadeStep = (float) (1.0 / (0.03 * sr));          // 30 ms stage crossfade

    osIndex = -1;
    rebuildOversampling ((int) pOs->load());
}

void BigBoyProcessor::rebuildOversampling (int factorIndex)
{
    osIndex = juce::jlimit (0, 3, factorIndex);
    auto& bank = osBank;
    for (int s = 0; s < numStages; ++s) bank[(size_t) s][(size_t) osIndex]->reset();
    for (int s = 0; s < numStages; ++s)
        for (auto& ch : stageCh[(size_t) s]) ch.prepareInterstage (kStages[s], sr * (1 << osIndex));
    latency = (int) std::round (bank[0][(size_t) osIndex]->getLatencyInSamples());
    setLatencySamples (latency);
    dryDelay.setDelay ((float) latency);
}

void BigBoyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numIn  = getTotalNumInputChannels();
    const int numOut = juce::jmin (getTotalNumOutputChannels(), maxCh);
    const int total  = buffer.getNumSamples();

    for (int ch = numIn; ch < getTotalNumOutputChannels(); ++ch)
    {
        if (numIn == 1 && ch == 1) buffer.copyFrom (1, 0, buffer, 0, 0, total);   // mono -> stereo
        else buffer.clear (ch, 0, total);
    }

    if ((int) pOs->load() != osIndex) rebuildOversampling ((int) pOs->load());

    const int wantStage = juce::jlimit (0, numStages - 1, (int) pStage->load());
    if (wantStage != curStage)
    {
        prevStage = (fade < 1.0f) ? prevStage : curStage;
        curStage = wantStage;
        prepareStage (curStage);
        osBank[(size_t) curStage][(size_t) osIndex]->reset();
        fade = 0.0f;
    }

    inGain.setTargetValue  (juce::Decibels::decibelsToGain (pInput->load()));
    outGain.setTargetValue (juce::Decibels::decibelsToGain (pOut->load()));
    mixAmt.setTargetValue  (pMix->load() / 100.0f);
    const bool agOn = pAuto->load() > 0.5f;
    if (agOn && ! agWasOn) { envDry = envWet = 0.0; agGain = 1.0; agPrimed = false; }
    agWasOn = agOn;

    float pkIn[2] = { 0, 0 }, pkOut[2] = { 0, 0 };

    auto renderStage = [&] (int s, juce::AudioBuffer<float>& dst, int start, int n, const float* gains)
    {
        for (int ch = 0; ch < numOut; ++ch)
        {
            const float* src = buffer.getReadPointer (ch, start);
            float* d = dst.getWritePointer (ch);
            auto& sc = stageCh[(size_t) s][(size_t) ch];
            for (int i = 0; i < n; ++i) d[i] = sc.pre (src[i] * gains[i]);
        }
        for (int ch = numOut; ch < maxCh; ++ch) dst.clear (ch, 0, n);

        // Drive: extra gain into this stage's own clipper(s), ramped across the block,
        // with the calibrated make-up so the knob changes harmonics rather than level
        const float d   = pDrive[(size_t) s]->load();
        const float dDb = d < 0.0f ? d * kDrive[s].downDb : d * kDrive[s].upDb;
        const float gT  = juce::Decibels::decibelsToGain (dDb);
        const float mT  = juce::Decibels::decibelsToGain (makeupDb (s, d));
        const float g0  = driveGainCur[(size_t) s], m0 = makeupCur[(size_t) s];
        driveGainCur[(size_t) s] = gT; makeupCur[(size_t) s] = mT;

        juce::dsp::AudioBlock<float> block (dst.getArrayOfWritePointers(), (size_t) maxCh, (size_t) n);
        auto& osm = *osBank[(size_t) s][(size_t) osIndex];
        auto up = osm.processSamplesUp (block);
        const auto& sh = shapers[(size_t) s];
        const auto& sh1 = firstShapers[(size_t) s];
        const auto& sp = kStages[s];
        const float drive = stageDrive[(size_t) s];
        const size_t nUp = up.getNumSamples();
        const float gStep = (gT - g0) / (float) nUp;
        for (size_t ch = 0; ch < (size_t) numOut; ++ch)
        {
            float* p = up.getChannelPointer (ch);
            auto& sc = stageCh[(size_t) s][ch];
            if (sp.twoClip)   // split the drive across both clippers
                for (size_t i = 0; i < nUp; ++i)
                {
                    const float g = std::sqrt (g0 + gStep * (float) i);
                    p[i] = sh.process (sc.interLp.process (sc.interHp.process (sh1.process (p[i] * sp.drive1 * g))) * drive * g);
                }
            else
                for (size_t i = 0; i < nUp; ++i) p[i] = sh.process (p[i] * drive * (g0 + gStep * (float) i));
        }
        osm.processSamplesDown (block);

        const float g = stageOut[(size_t) s];
        const float mStep = (mT - m0) / (float) n;
        for (int ch = 0; ch < numOut; ++ch)
        {
            float* out = dst.getWritePointer (ch);
            auto& sc = stageCh[(size_t) s][(size_t) ch];
            for (int i = 0; i < n; ++i) out[i] = sc.post (out[i]) * g * (m0 + mStep * (float) i);
        }
    };

    std::array<float, 4096> gains {};
    for (int start = 0; start < total; )
    {
        const int n = juce::jmin (blockSize, total - start, (int) gains.size());

        for (int i = 0; i < n; ++i) gains[(size_t) i] = inGain.getNextValue();

        // input meter + aligned dry signal
        for (int ch = 0; ch < numOut; ++ch)
        {
            const float* src = buffer.getReadPointer (ch, start);
            float* d = dryBuf.getWritePointer (ch);
            for (int i = 0; i < n; ++i)
            {
                pkIn[ch] = juce::jmax (pkIn[ch], std::abs (src[i]));
                dryDelay.pushSample (ch, src[i]);
                d[i] = dryDelay.popSample (ch);
            }
        }

        renderStage (curStage, wetBuf, start, n, gains.data());

        if (fade < 1.0f)
        {
            renderStage (prevStage, tmpBuf, start, n, gains.data());
            for (int i = 0; i < n; ++i)
            {
                const float a = juce::jmin (1.0f, fade + fadeStep * (float) i);
                for (int ch = 0; ch < numOut; ++ch)
                    wetBuf.getWritePointer (ch)[i] = wetBuf.getReadPointer (ch)[i] * a
                                                   + tmpBuf.getReadPointer (ch)[i] * (1.0f - a);
            }
            fade = juce::jmin (1.0f, fade + fadeStep * (float) n);
        }

        // auto gain: take the starting level from the first audible block, so
        // the output doesn't jump while the loudness windows fill up
        if (agOn && ! agPrimed)
        {
            double d = 0.0, w = 0.0;
            for (int ch = 0; ch < numOut; ++ch)
                for (int i = 0; i < n; ++i)
                {
                    const double dv = dryBuf.getReadPointer (ch)[i], wv = wetBuf.getReadPointer (ch)[i];
                    d += dv * dv; w += wv * wv;
                }
            d /= n; w /= n;
            if (d > 1.0e-8 && w > 1.0e-12)
            {
                envDry = d; envWet = w;
                agGain = juce::jlimit (0.063, 15.85, std::sqrt (d / w));
                agPrimed = true;
            }
        }

        // auto gain, mix, output
        for (int i = 0; i < n; ++i)
        {
            double dSq = 0.0, wSq = 0.0;
            for (int ch = 0; ch < numOut; ++ch)
            {
                const double dv = dryBuf.getReadPointer (ch)[i], wv = wetBuf.getReadPointer (ch)[i];
                dSq += dv * dv; wSq += wv * wv;
            }
            float ag = 1.0f;
            if (agOn)
            {
                envDry += envCoef * (dSq - envDry);
                envWet += envCoef * (wSq - envWet);
                if (envDry > 1.0e-8 && envWet > 1.0e-12)   // hold gain in silence
                {
                    const double target = juce::jlimit (0.063, 15.85, std::sqrt (envDry / envWet)); // +-24 dB
                    agGain += agCoef * (target - agGain);
                }
                ag = (float) agGain;
            }

            const float m = mixAmt.getNextValue();
            const float og = outGain.getNextValue();
            for (int ch = 0; ch < numOut; ++ch)
            {
                const float y = (dryBuf.getReadPointer (ch)[i] * (1.0f - m) + wetBuf.getReadPointer (ch)[i] * ag * m) * og;
                buffer.getWritePointer (ch, start)[i] = y;
                pkOut[ch] = juce::jmax (pkOut[ch], std::abs (y));
            }
        }
        start += n;
    }

    if (numOut == 1) { pkIn[1] = pkIn[0]; pkOut[1] = pkOut[0]; }
    for (int ch = 0; ch < 2; ++ch)
    {
        meterIn[(size_t) ch]  = juce::jmax (meterIn[(size_t) ch].load(),  pkIn[ch]);
        meterOut[(size_t) ch] = juce::jmax (meterOut[(size_t) ch].load(), pkOut[ch]);
    }
    autoGainDb = agOn ? (float) juce::Decibels::gainToDecibels (agGain) : 0.0f;
}

// ---- programs = factory presets -------------------------------------------
int BigBoyProcessor::getNumPrograms() { return presets.getNumFactory(); }
int BigBoyProcessor::getCurrentProgram() { return juce::jmin (presets.getCurrentIndex(), presets.getNumFactory() - 1); }
void BigBoyProcessor::setCurrentProgram (int i) { presets.load (i); }
const juce::String BigBoyProcessor::getProgramName (int i) { return presets.getNames()[i]; }

// ---- A/B ------------------------------------------------------------------
void BigBoyProcessor::selectAB (int slot)
{
    if (slot == abSlot) return;
    abStates[abSlot] = apvts.copyState();
    abSlot = slot;
    apvts.replaceState (abStates[abSlot].createCopy());
}

void BigBoyProcessor::copyAToB()
{
    if (abSlot == 0) abStates[1] = apvts.copyState();
    else { abStates[1] = abStates[0].createCopy(); apvts.replaceState (abStates[0].createCopy()); }
}

// ---- state ----------------------------------------------------------------
void BigBoyProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("presetName", presets.getCurrentName(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void BigBoyProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
    {
        auto tree = juce::ValueTree::fromXml (*xml);
        if (tree.hasType (apvts.state.getType()))
        {
            presets.setCurrentNameOnly (tree.getProperty ("presetName", "Default").toString());
            apvts.replaceState (tree);
        }
    }
}

juce::AudioProcessorEditor* BigBoyProcessor::createEditor() { return new BigBoyEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new BigBoyProcessor(); }
