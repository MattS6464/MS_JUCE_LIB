#pragma once

#include <JuceHeader.h>
#include <cmath>

class DCFilter
{
public:
    // CONSTANTS
    static constexpr double TWOPI = 6.283185307179586476925286766559;
    static constexpr float INITIAL_CUTOFF = 10.0f;

    // CONSTRUCTOR & DESTRUCTOR
    DCFilter() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f),
        m_coeff(0.0),
        m_oldCutoff(INITIAL_CUTOFF)
    {
    }
    
    ~DCFilter() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_x1.resize(m_numChannels, 0.0);
        m_y1.resize(m_numChannels, 0.0);

        m_cutoff.reset(sampleRate, m_smoothTime);

        reset();
    }

    void reset()
    {
        m_cutoff.setCurrentAndTargetValue(INITIAL_CUTOFF);

        m_coeff = std::exp(-TWOPI * INITIAL_CUTOFF / m_sampleRate);

        std::fill(m_x1.begin(), m_x1.end(), 0.0);
        std::fill(m_y1.begin(), m_y1.end(), 0.0);
    }

    // SETTERS
    void setCutoff(float cutoff)
    {
        m_cutoff.setTargetValue(cutoff);
    }

    // PROCESS
    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        for (int sample = 0; sample < numSamples; ++sample)
        {
            updateCoefficients();

            for (int channel = 0; channel < numChannels; ++channel)
            {
                float* input = buffer.getWritePointer(channel);
                const double x = static_cast<double>(input[sample]);
                
                const double y = m_coeff * (m_y1[channel] + x - m_x1[channel]);
                
                m_x1[channel] = x;
                m_y1[channel] = y;

                input[sample] = y;
            }
        }
    }

private:

    // PRIVATE HELPERS
    void updateCoefficients()
    {
        const float cutoff = m_cutoff.getNextValue();

        if (cutoff != m_oldCutoff)
        {
            m_oldCutoff = cutoff;
            m_coeff = std::exp(-TWOPI * cutoff / m_sampleRate);
        }
    }
    
    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    float m_oldCutoff;
    float m_coeff;

    std::vector<double> m_x1;
    std::vector<double> m_y1;

    juce::SmoothedValue<float> m_cutoff;
};
