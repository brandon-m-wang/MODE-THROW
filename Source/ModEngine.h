#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>

class ModEngine
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        numChannels = static_cast<int> (spec.numChannels);

        int maxDelaySamples = static_cast<int> (0.05 * sampleRate) + 16;
        delayLine.setMaximumDelayInSamples (maxDelaySamples);
        delayLine.prepare (spec);

        reset();
    }

    void reset()
    {
        delayLine.reset();

        for (int ch = 0; ch < 2; ++ch)
        {
            lfoPhase[ch] = 0.0;
            prevDelayFeedback[ch] = 0.0f;
            prevAllPassFeedback[ch] = 0.0f;

            for (int s = 0; s < numAllPassStages; ++s)
                allPassState[ch][s] = 0.0f;
        }

        currentLfoValue = 0.5f;
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int channels = juce::jmin (numChannels, buffer.getNumChannels());

        const double lfoInc = static_cast<double> (rate) / sampleRate;
        const float fb = juce::jlimit (-0.95f, 0.95f, feedback);

        // Character-derived parameters
        // 0.0 = chorus (long delay), 0.5 = flanger (short delay), 0.6-1.0 = crossfade to phaser
        float charNorm = juce::jlimit (0.0f, 1.0f, character / 0.5f);
        float baseDelayMs = 7.0f - charNorm * 6.0f;   // 7ms → 1ms
        float modRangeMs  = 5.0f - charNorm * 4.1f;   // 5ms → 0.9ms

        float baseDelaySamples = static_cast<float> (baseDelayMs * sampleRate / 1000.0);
        float modRangeSamples  = static_cast<float> (modRangeMs * sampleRate / 1000.0);

        // Crossfade: character < 0.6 = delay only, 0.6-1.0 = fade to all-pass
        float allPassMix = 0.0f;
        if (character > 0.6f)
            allPassMix = (character - 0.6f) / 0.4f;

        // Apply stereo LFO phase offset based on width
        double phaseOffset = static_cast<double> (width) * 0.5;

        // Ensure channel 1 has the right offset from channel 0
        if (channels > 1)
        {
            double desiredPhase1 = lfoPhase[0] + phaseOffset;
            if (desiredPhase1 >= 1.0) desiredPhase1 -= 1.0;
            lfoPhase[1] = desiredPhase1;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            // Compute LFO values per channel
            float lfoValues[2];
            for (int ch = 0; ch < channels; ++ch)
            {
                lfoValues[ch] = static_cast<float> (std::sin (2.0 * juce::MathConstants<double>::pi * lfoPhase[ch]));

                lfoPhase[ch] += lfoInc;
                if (lfoPhase[ch] >= 1.0)
                    lfoPhase[ch] -= 1.0;
            }

            // Store mono LFO value (unipolar 0-1) for filter modulation
            currentLfoValue = (lfoValues[0] + 1.0f) * 0.5f;

            for (int ch = 0; ch < channels; ++ch)
            {
                float input = buffer.getSample (ch, i);
                float lfoVal = lfoValues[ch];

                // === Delay path (chorus/flanger) ===
                float delayTimeSamples = baseDelaySamples + depth * modRangeSamples * lfoVal;
                delayTimeSamples = juce::jlimit (0.1f, static_cast<float> (delayLine.getMaximumDelayInSamples() - 1), delayTimeSamples);

                float delayInput = input + prevDelayFeedback[ch] * fb;
                delayLine.pushSample (ch, delayInput);
                float delayOutput = delayLine.popSample (ch, delayTimeSamples);
                prevDelayFeedback[ch] = delayOutput;

                // === All-pass path (phaser) ===
                float apCoeff = juce::jlimit (-0.99f, 0.99f, lfoVal * depth * 0.9f);
                float apInput = input + prevAllPassFeedback[ch] * fb;

                float apOutput = apInput;
                for (int s = 0; s < numAllPassStages; ++s)
                {
                    float y = -apCoeff * apOutput + allPassState[ch][s];
                    allPassState[ch][s] = apOutput + apCoeff * y;
                    apOutput = y;
                }
                prevAllPassFeedback[ch] = apOutput;

                // === Mix paths based on character ===
                float output = delayOutput * (1.0f - allPassMix) + apOutput * allPassMix;

                buffer.setSample (ch, i, output);
            }
        }
    }

    float getCurrentLfoValue() const { return currentLfoValue; }

    void setCharacter (float c)  { character = c; }
    void setRate (float r)       { rate = r; }
    void setDepth (float d)      { depth = d; }
    void setFeedback (float f)   { feedback = f; }
    void setWidth (float w)      { width = w; }

private:
    static constexpr int numAllPassStages = 6;

    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Lagrange3rd> delayLine { 9600 };

    double lfoPhase[2] = { 0.0, 0.0 };
    float prevDelayFeedback[2] = { 0.0f, 0.0f };
    float prevAllPassFeedback[2] = { 0.0f, 0.0f };
    float allPassState[2][numAllPassStages] = {};

    float currentLfoValue = 0.5f;

    float character = 0.33f;
    float rate = 1.0f;
    float depth = 0.5f;
    float feedback = 0.0f;
    float width = 0.7f;

    double sampleRate = 44100.0;
    int numChannels = 2;
};
