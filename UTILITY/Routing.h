#pragma once

#include <JuceHeader.h>

class Routing
{
public:

    // ENUMS
    enum class channelMode
    {
        mono,
        stereo,
        left,
        right,
        swap,
        side
    };

    // CONSTRUCTOR & DESTRUCTOR
    Routing() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f),
        m_mode(channelMode::stereo)
    {   
    }
    
    ~Routing() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_LL.reset(m_sampleRate, m_smoothTime);
        m_LR.reset(m_sampleRate, m_smoothTime);
        m_RL.reset(m_sampleRate, m_smoothTime);
        m_RR.reset(m_sampleRate, m_smoothTime);
        
        setMatrix(m_mode);

        reset();
    }

    void reset()
    {
        m_LL.setCurrentAndTargetValue(m_LL.getTargetValue());
        m_LR.setCurrentAndTargetValue(m_LR.getTargetValue());
        m_RL.setCurrentAndTargetValue(m_RL.getTargetValue());
        m_RR.setCurrentAndTargetValue(m_RR.getTargetValue());
    }

    // SETTERS
    void setRouting(channelMode routing)
    {
        m_mode = routing;
        setMatrix(m_mode);
    }

    void setRouting(int routing)
    {
        setRouting(static_cast<channelMode>(routing));
    }

    // PROCESS
    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        jassert(numChannels == m_numChannels == 2); // ensure stereo

        float* left = buffer.getWritePointer(0);
        float* right = buffer.getWritePointer(1);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            float outL = (left[sample] * m_LL.getNextValue()) + (right[sample] * m_LR.getNextValue());
            float outR = (left[sample] * m_RL.getNextValue()) + (right[sample] * m_RR.getNextValue());

            left[sample] = outL;
            right[sample] = outR;
        }
    }

private:

    // PRIVATE HELPERS
    void setMatrix(channelMode mode)
    {
        switch (mode)
        {
            case channelMode::mono:
                m_LL.setTargetValue(0.5f);
                m_LR.setTargetValue(0.5f);
                m_RL.setTargetValue(0.5f);
                m_RR.setTargetValue(0.5f);
                break;

            case channelMode::stereo:
                m_LL.setTargetValue(1.0f);
                m_LR.setTargetValue(0.0f);
                m_RL.setTargetValue(0.0f);
                m_RR.setTargetValue(1.0f);
                break;

            case channelMode::left:
                m_LL.setTargetValue(1.0f);
                m_LR.setTargetValue(0.0f);
                m_RL.setTargetValue(1.0f);
                m_RR.setTargetValue(0.0f);
                break;

            case channelMode::right:
                m_LL.setTargetValue(0.0f);
                m_LR.setTargetValue(1.0f);
                m_RL.setTargetValue(0.0f);
                m_RR.setTargetValue(1.0f);
                break;

            case channelMode::swap:
                m_LL.setTargetValue(0.0f);
                m_LR.setTargetValue(1.0f);
                m_RL.setTargetValue(1.0f);
                m_RR.setTargetValue(0.0f);
                break;

            case channelMode::side:
                m_LL.setTargetValue(0.5f);
                m_LR.setTargetValue(-0.5f); 
                m_RL.setTargetValue(-0.5f); 
                m_RR.setTargetValue(0.5f); 
                break;
        }
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    channelMode m_mode;

    juce::SmoothedValue<float> m_LL;
    juce::SmoothedValue<float> m_LR;
    juce::SmoothedValue<float> m_RL;
    juce::SmoothedValue<float> m_RR;
};
