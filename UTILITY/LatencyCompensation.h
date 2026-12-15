#pragma once

#include <JuceHeader.h>

class LatencyCompensation
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    LatencyCompensation() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f),
        m_maxDelaySamples(0),
        m_writeIndex(0)
    {   
    }
    
    ~LatencyCompensation() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime, float maxDelayTimeMs)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;
        m_maxDelaySamples = static_cast<int>(std::ceil(maxDelayTimeMs * m_sampleRate * 0.001f));

        m_buffer.setSize(m_numChannels, m_maxDelaySamples + 1);

        m_delaySamples.reset(m_sampleRate, m_smoothTime);

        reset();
    }

    void reset()
    {
        m_buffer.clear();
        m_delaySamples.setCurrentAndTargetValue(m_delaySamples.getTargetValue());

        m_writeIndex = 0;
    }

    // SETTERS
    void setDelayInSamples(int delaySamples)
    {
        m_delaySamples.setTargetValue(juce::jlimit(0, m_maxDelaySamples, delaySamples));
    }

    // PROCESS
    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        const int bufferSize = m_buffer.getNumSamples();

        for (int sample = 0; sample < numSamples; ++sample)
        {
            const int delaySamples = static_cast<int>(m_delaySamples.getNextValue());
            const int readPosition =(m_writeIndex - delaySamples + bufferSize) % bufferSize;

            for (int channel = 0; channel < numChannels; ++channel)
            {
                float* input = buffer.getWritePointer(channel);
                float* delay = m_buffer.getWritePointer(channel);

                const float delayedSample = delay[readPosition];

                delay[m_writeIndex] = input[sample];
                input[sample] = delayedSample;
            }

            ++m_writeIndex;

            if (m_writeIndex >= bufferSize)
                m_writeIndex = 0;
        }
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;
    int m_maxDelaySamples;
    int m_writeIndex;

    juce::AudioBuffer<float> m_buffer;

    juce::SmoothedValue<float> m_delaySamples;
};
