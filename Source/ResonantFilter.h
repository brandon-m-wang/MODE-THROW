#pragma once

#include <juce_dsp/juce_dsp.h>
#include <cmath>

class ResonantFilter
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        sampleRate = spec.sampleRate;
        svf.prepare (spec);
        svf.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        svf.setCutoffFrequency (baseCutoff);
        svf.setResonance (0.707f);
    }

    void reset()
    {
        svf.reset();
    }

    void process (juce::AudioBuffer<float>& buffer, float lfoValue)
    {
        // Modulate cutoff with LFO
        float lfoBipolar = lfoValue * 2.0f - 1.0f;
        float octaveShift = lfoBipolar * lfoAmount * 2.0f;
        float modulatedCutoff = baseCutoff * std::pow (2.0f, octaveShift);
        modulatedCutoff = juce::jlimit (20.0f, 20000.0f, modulatedCutoff);
        svf.setCutoffFrequency (modulatedCutoff);

        // Map resonance: 0 → Q=0.707, 1 → Q=20
        float q = 0.707f + resonance * (20.0f - 0.707f);
        svf.setResonance (q);

        juce::dsp::AudioBlock<float> block (buffer);
        juce::dsp::ProcessContextReplacing<float> context (block);
        svf.process (context);
    }

    void setCutoff (float hz)         { baseCutoff = hz; }
    void setResonance (float r)       { resonance = r; }
    void setLfoAmount (float amount)  { lfoAmount = amount; }

    void setMode (int mode)
    {
        switch (mode)
        {
            case 0: svf.setType (juce::dsp::StateVariableTPTFilterType::lowpass);  break;
            case 1: svf.setType (juce::dsp::StateVariableTPTFilterType::bandpass); break;
            case 2: svf.setType (juce::dsp::StateVariableTPTFilterType::highpass); break;
            default: break;
        }
    }

private:
    juce::dsp::StateVariableTPTFilter<float> svf;

    float baseCutoff = 2000.0f;
    float resonance = 0.0f;
    float lfoAmount = 0.0f;
    double sampleRate = 44100.0;
};
