#pragma once

#include <JuceHeader.h>

struct GainReduction
{
    // CONSTRUCTOR & DESTRUCTOR
    GainReduction() = default;    
    ~GainReduction() = default;

    // PROCESS
    void processBlock(const juce::AudioBuffer<float>& gainBuf, juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        const float* gainReduction = gainBuf.getReadPointer(0);

        for (int i = 0; i < numSamples; ++i)
        {
            const float gain = std::pow(10.0f, -gainReduction[i] / 20.0f);

            for (int ch = 0; ch < numChannels; ++ch)
                buffer.getWritePointer(ch)[i] *= gain;
        }
    }
};