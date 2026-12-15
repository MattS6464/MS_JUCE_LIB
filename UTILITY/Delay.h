#pragma once

#include <JuceHeader.h>
#include <algorithm>
#include <cmath>
#include <vector>

class Delay
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    Delay() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f),
        m_maxDelaySamples(0),
        m_bufferSize(0),
        m_writeIndex(0)
    {   
    }
    
    ~Delay() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime, float maxDelayTimeMs)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_maxDelaySamples = static_cast<int>(std::ceil(maxDelayTimeMs * m_sampleRate * 0.001f));

        m_bufferSize = m_maxDelaySamples + 4; // extra samples for interpolation
        m_delayBuffer.setSize(m_numChannels, m_bufferSize);
        m_delayBuffer.clear();

        m_delayTimeInSamples.resize(m_numChannels);

        for (auto& delayTime : m_delayTimeInSamples)
            delayTime.reset(m_sampleRate, m_smoothTime);
        
        reset();
    }

    void reset()
    {
        m_delayBuffer.clear();

        for (auto& delayTime : m_delayTimeInSamples)
            delayTime.setCurrentAndTargetValue(delayTime.getTargetValue());

        m_writeIndex = 0;
    }

    // SETTERS

    // Set delay times for all channels
    void setDelayInMs(float delayTimeMs)
    {
        setDelayInSamples(delayTimeMs * m_sampleRate * 0.001f);
    }

    void setDelayInSamples(float delayTimeSamples)
    {
        delayTimeSamples = std::clamp(delayTimeSamples, 0.0f, static_cast<float>(m_maxDelaySamples));

        for (auto& delayTime : m_delayTimeInSamples)
            delayTime.setTargetValue(delayTimeSamples);
    }

    // set delay time for a specific channel
    void setDelayInMs(float delayTimeMs, int channel)
    {
        setDelayInSamples(delayTimeMs * m_sampleRate * 0.001f, channel);
    }

    void setDelayInSamples(float delayTimeSamples, int channel)
    {
        delayTimeSamples = std::clamp(delayTimeSamples, 0.0f, static_cast<float>(m_maxDelaySamples));
        m_delayTimeInSamples[channel].setTargetValue(delayTimeSamples);
    }

    // PROCESS
    void processSample(float& input, int channel = 0)
    {
        const float delayTimeSamples = m_delayTimeInSamples[channel].getNextValue();

        // write input sample to delay buffer
        m_delayBuffer.setSample(channel, m_writeIndex, input);

        // calculate read index and wrap
        float readIndex = static_cast<float>(m_writeIndex) - delayTimeSamples;
        readIndex = (readIndex < 0.0f) ? readIndex + static_cast<float>(m_bufferSize) : readIndex;

        // apply interpolation and output
        input = readInterpolatedSample(channel, readIndex);
    }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        for (int sample = 0; sample < numSamples; ++sample)
        {
            for (int channel = 0; channel < numChannels; ++channel)
            {
                float* input = buffer.getWritePointer(channel);
                processSample(input[sample], channel);
            }

            advance();
        }
    }

    // PUBLIC HELPERS
    void advance()
    {
       if (++m_writeIndex >= m_bufferSize)
            m_writeIndex = 0;
    }

private:

    // PRIVATE HELPERS
    float readInterpolatedSample(int channel, float readIndex) const
    {
        const int index1 = static_cast<int>(readIndex);
        const float t = readIndex - static_cast<float>(index1);

        const int index0 = wrapIndex(index1 - 1);
        const int index2 = wrapIndex(index1 + 1);
        const int index3 = wrapIndex(index1 + 2);

        const float x0 = m_delayBuffer.getSample(channel, index0);
        const float x1 = m_delayBuffer.getSample(channel, index1);
        const float x2 = m_delayBuffer.getSample(channel, index2);
        const float x3 = m_delayBuffer.getSample(channel, index3);

        // Catmull-Rom cubic interpolation.
        const float a = -0.5f * x0 + 1.5f * x1
                      - 1.5f * x2 + 0.5f * x3;

        const float b = x0 - 2.5f * x1
                      + 2.0f * x2 - 0.5f * x3;

        const float c = -0.5f * x0 + 0.5f * x2;

        return ((a * t + b) * t + c) * t + x1;
    }

    int wrapIndex(int index) const
    {
        if (index < 0)
            return index + m_bufferSize;
        else if (index >= m_bufferSize)
            return index - m_bufferSize;
        else
            return index;
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;
    int m_maxDelaySamples;
    int m_bufferSize;
    int m_writeIndex;

    juce::AudioBuffer<float> m_delayBuffer;

    std::vector<juce::SmoothedValue<float>> m_delayTimeInSamples;
};
