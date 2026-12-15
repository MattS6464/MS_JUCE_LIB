#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <algorithm>

class Width
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    Width() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f)
    {
    }
    
    ~Width() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_width.reset(m_sampleRate, m_smoothTime);
        
        reset();
    }

    void reset()
    {
        m_width.setCurrentAndTargetValue(m_width.getTargetValue());
    }

    // SETTERS
    void setWidth(float width)
    {
        m_width.setTargetValue(width);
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
            const float width = m_width.getNextValue();

            const float mid = (left[sample] + right[sample]) * 0.5f;
            const float side = (left[sample] - right[sample]) * 0.5f;

            left[sample] = mid + side * width;
            right[sample] = mid - side * width;
        }
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    juce::SmoothedValue<float> m_width;
};
