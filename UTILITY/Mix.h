#pragma once

#include <JuceHeader.h>
#include <cmath>

class Mix
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    Mix() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f)
    {   
    }
    
    ~Mix() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_mix.reset(m_sampleRate, m_smoothTime);
        
        reset();
    }

    void reset()
    {
        m_mix.setCurrentAndTargetValue(m_mix.getTargetValue());
    }

    // SETTERS
    void setMix(float mix)
    {
        m_mix.setTargetValue(mix);
    }

    // PROCESS
    //returns the wet buffer with mix applied, leaving the dry buffer untouched
    void processBlock(juce::AudioBuffer<float>& dryBuffer, juce::AudioBuffer<float>& wetBuffer)
    {
        const int numSamples = dryBuffer.getNumSamples();
        const int numChannels = dryBuffer.getNumChannels();

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const float mix = m_mix.getNextValue();
            
            for (int channel = 0; channel < numChannels; ++channel)
            {
                const float* dryData = dryBuffer.getReadPointer(channel);
                float* wetData = wetBuffer.getWritePointer(channel);

                wetData[sample] = dryData[sample] * (1.0f - mix) + wetData[sample] * mix;
            }
        }
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    juce::SmoothedValue<float> m_mix;
};
