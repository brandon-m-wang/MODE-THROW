#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>

class OTTCompressor
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        int maxChannels = static_cast<int> (spec.numChannels);
        int maxSamples = static_cast<int> (spec.maximumBlockSize);

        // Set up crossover filters
        crossoverLow.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        crossoverLow.setCutoffFrequency (200.0f);
        crossoverLow.prepare (spec);

        crossoverLowHP.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
        crossoverLowHP.setCutoffFrequency (200.0f);
        crossoverLowHP.prepare (spec);

        crossoverHigh.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        crossoverHigh.setCutoffFrequency (3000.0f);
        crossoverHigh.prepare (spec);

        crossoverHighHP.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
        crossoverHighHP.setCutoffFrequency (3000.0f);
        crossoverHighHP.prepare (spec);

        // Set up envelope followers
        for (int band = 0; band < 3; ++band)
        {
            envFollower[band].setAttackTime (1.0f);
            envFollower[band].setReleaseTime (50.0f);
            envFollower[band].setLevelCalculationType (
                juce::dsp::BallisticsFilterLevelCalculationType::peak);
            envFollower[band].prepare (spec);
        }

        // Allocate temp buffers
        lowBand.setSize (maxChannels, maxSamples);
        midBand.setSize (maxChannels, maxSamples);
        highBand.setSize (maxChannels, maxSamples);
        dryBuffer.setSize (maxChannels, maxSamples);
        midHighTemp.setSize (maxChannels, maxSamples);
    }

    void reset()
    {
        crossoverLow.reset();
        crossoverLowHP.reset();
        crossoverHigh.reset();
        crossoverHighHP.reset();

        for (int band = 0; band < 3; ++band)
            envFollower[band].reset();
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        if (amount < 0.001f)
            return;

        const int numSamples = buffer.getNumSamples();
        const int channels = buffer.getNumChannels();

        // Ensure temp buffers are large enough
        if (lowBand.getNumSamples() < numSamples || lowBand.getNumChannels() < channels)
        {
            lowBand.setSize (channels, numSamples, false, false, true);
            midBand.setSize (channels, numSamples, false, false, true);
            highBand.setSize (channels, numSamples, false, false, true);
            dryBuffer.setSize (channels, numSamples, false, false, true);
            midHighTemp.setSize (channels, numSamples, false, false, true);
        }

        // Save dry copy
        for (int ch = 0; ch < channels; ++ch)
            dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);

        // Split into bands using block processing
        // Low band
        for (int ch = 0; ch < channels; ++ch)
            lowBand.copyFrom (ch, 0, buffer, ch, 0, numSamples);
        {
            juce::dsp::AudioBlock<float> lowBlock (lowBand);
            lowBlock = lowBlock.getSubBlock (0, static_cast<size_t> (numSamples));
            juce::dsp::ProcessContextReplacing<float> ctx (lowBlock);
            crossoverLow.process (ctx);
        }

        // Mid+High (highpass of low crossover)
        for (int ch = 0; ch < channels; ++ch)
            midHighTemp.copyFrom (ch, 0, buffer, ch, 0, numSamples);
        {
            juce::dsp::AudioBlock<float> midHighBlock (midHighTemp);
            midHighBlock = midHighBlock.getSubBlock (0, static_cast<size_t> (numSamples));
            juce::dsp::ProcessContextReplacing<float> ctx (midHighBlock);
            crossoverLowHP.process (ctx);
        }

        // Mid band (lowpass of high crossover on midHighTemp)
        for (int ch = 0; ch < channels; ++ch)
            midBand.copyFrom (ch, 0, midHighTemp, ch, 0, numSamples);
        {
            juce::dsp::AudioBlock<float> midBlock (midBand);
            midBlock = midBlock.getSubBlock (0, static_cast<size_t> (numSamples));
            juce::dsp::ProcessContextReplacing<float> ctx (midBlock);
            crossoverHigh.process (ctx);
        }

        // High band (highpass of high crossover on midHighTemp)
        for (int ch = 0; ch < channels; ++ch)
            highBand.copyFrom (ch, 0, midHighTemp, ch, 0, numSamples);
        {
            juce::dsp::AudioBlock<float> highBlock (highBand);
            highBlock = highBlock.getSubBlock (0, static_cast<size_t> (numSamples));
            juce::dsp::ProcessContextReplacing<float> ctx (highBlock);
            crossoverHighHP.process (ctx);
        }

        // Process each band
        processBand (lowBand, 0, channels, numSamples, makeupGainDb[0]);
        processBand (midBand, 1, channels, numSamples, makeupGainDb[1]);
        processBand (highBand, 2, channels, numSamples, makeupGainDb[2]);

        // Recombine and crossfade with dry
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* output = buffer.getWritePointer (ch);
            auto* low  = lowBand.getReadPointer (ch);
            auto* mid  = midBand.getReadPointer (ch);
            auto* high = highBand.getReadPointer (ch);
            auto* dry  = dryBuffer.getReadPointer (ch);

            for (int i = 0; i < numSamples; ++i)
            {
                float compressed = low[i] + mid[i] + high[i];
                output[i] = dry[i] * (1.0f - amount) + compressed * amount;
            }
        }
    }

    void setAmount (float a) { amount = a; }

private:
    void processBand (juce::AudioBuffer<float>& band, int bandIndex,
                      int channels, int numSamples, float makeupDb)
    {
        for (int ch = 0; ch < channels; ++ch)
        {
            auto* samples = band.getWritePointer (ch);

            for (int i = 0; i < numSamples; ++i)
            {
                float absVal = std::abs (samples[i]);
                float env = envFollower[bandIndex].processSample (ch, absVal);
                samples[i] = compressSample (samples[i], env);
            }
        }

        float makeupGain = juce::Decibels::decibelsToGain (makeupDb);
        band.applyGain (0, numSamples, makeupGain);
    }

    float compressSample (float inputSample, float envelopeLinear) const
    {
        float envDb = juce::Decibels::gainToDecibels (envelopeLinear, -100.0f);
        float gainDb = 0.0f;

        // Downward compression: reduce signals above threshold (4:1)
        if (envDb > downwardThresholdDb)
        {
            float excess = envDb - downwardThresholdDb;
            float compressedExcess = excess / downwardRatio;
            gainDb = compressedExcess - excess;
        }

        // Upward compression: boost signals below lower threshold
        if (envDb < upwardThresholdDb && envDb > -100.0f)
        {
            float deficit = upwardThresholdDb - envDb;
            float boostAmount = deficit * (1.0f - upwardRatio);
            gainDb += boostAmount;
        }

        return inputSample * juce::Decibels::decibelsToGain (gainDb);
    }

    // Crossover filters (separate LP/HP instances for phase-coherent splitting)
    juce::dsp::LinkwitzRileyFilter<float> crossoverLow;
    juce::dsp::LinkwitzRileyFilter<float> crossoverLowHP;
    juce::dsp::LinkwitzRileyFilter<float> crossoverHigh;
    juce::dsp::LinkwitzRileyFilter<float> crossoverHighHP;

    // Envelope followers per band
    juce::dsp::BallisticsFilter<float> envFollower[3];

    // Temp buffers
    juce::AudioBuffer<float> lowBand, midBand, highBand;
    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> midHighTemp;

    float amount = 0.0f;
    double sampleRate = 44100.0;

    static constexpr float downwardThresholdDb = -20.0f;
    static constexpr float upwardThresholdDb   = -40.0f;
    static constexpr float downwardRatio       = 4.0f;
    static constexpr float upwardRatio         = 0.5f;
    static constexpr float makeupGainDb[3]     = { 2.0f, 3.0f, 4.0f };
};
