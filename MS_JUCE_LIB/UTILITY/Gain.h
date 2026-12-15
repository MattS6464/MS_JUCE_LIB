#pragma once

#include <JuceHeader.h>
#include <cmath>

class Gain
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    Gain() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f)
    {   
    }
    
    ~Gain() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_gainAmp.reset(m_sampleRate, m_smoothTime);
        
        reset();
    }

    void reset()
    {
        m_gainAmp.setCurrentAndTargetValue(m_gainAmp.getTargetValue());
    }

    // SETTERS
    void setGainDB(float gainDb)
    {
        m_gainAmp.setTargetValue(std::pow(10.0, gainDb / 20.0f));
    }

    void setGainAmp(float gainAmp)
    {
        m_gainAmp.setTargetValue(gainAmp);
    }

    // PROCESS
    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const float gain = m_gainAmp.getNextValue();
            
            for (int channel = 0; channel < numChannels; ++channel)
            {
                float* channelData = buffer.getWritePointer(channel);
                channelData[sample] *= gain;
            }
        }
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    juce::SmoothedValue<float> m_gainAmp;
};
