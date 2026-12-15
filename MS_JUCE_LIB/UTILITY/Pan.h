#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <algorithm>

class Pan
{
public:
    // CONSTANTS
    static constexpr float HALF_PI = 1.57079632679489661923f;
    static constexpr float GAIN_COMP = 1.4125; // 3dB

    // CONSTRUCTOR & DESTRUCTOR
    Pan() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f)
    {   
    }
    
    ~Pan() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_pan.reset(m_sampleRate, m_smoothTime);
        
        reset();
    }

    void reset()
    {
        m_pan.setCurrentAndTargetValue(m_pan.getTargetValue());
    }

    // SETTERS
    void setPan(float pan)
    {
        pan = juce::jlimit(-1.0f, 1.0f, pan);
        m_pan.setTargetValue(pan);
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
            const float panPos = m_pan.getNextValue();

            const float angle = (panPos + 1.0f) * 0.5f * HALF_PI;

            // equal pan plus 3db gain to normalise
            const float gainL = std::cos(angle) * GAIN_COMP;
            const float gainR = std::sin(angle) * GAIN_COMP;

            left[sample] *= gainL;
            right[sample] *= gainR;
        }
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    juce::SmoothedValue<float> m_pan;
};
