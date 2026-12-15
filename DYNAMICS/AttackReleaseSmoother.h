#pragma once

#include <JuceHeader.h>
#include <cmath>

class AttackReleaseSmoother
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    AttackReleaseSmoother() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f),
        m_attackAlpha(1.0),
        m_releaseAlpha(1.0),
        m_gainReduction(0.0)
    {
    }
    
    ~AttackReleaseSmoother() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, int blockSize, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_attack.reset(m_sampleRate, m_smoothTime);
        m_release.reset(m_sampleRate, m_smoothTime);

        m_smoothBuffer.setSize(1, blockSize);

        reset();
    }

    void reset()
    {
        m_attack.setCurrentAndTargetValue(m_attack.getTargetValue());
        m_release.setCurrentAndTargetValue(m_release.getTargetValue());

        m_smoothBuffer.clear();
        
        m_gainReduction = 0.0f;
    }

    // SETTERS
    void setAttack(float attack)
    {
        m_attack.setTargetValue(std::max(0.001f,attack));
    }

    void setRelease(float release)
    {
        m_release.setTargetValue(std::max(0.001f,release));
    }

    // PROCESS
    const juce::AudioBuffer<float>& processBlock(const juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        const float* input = buffer.getReadPointer(0);
        float* output = m_smoothBuffer.getWritePointer(0);

        for (int i = 0; i < numSamples; ++i)
        {
            m_attackAlpha = std::exp(-1.0 / (m_attack.getNextValue() * 0.001 * m_sampleRate));
            m_releaseAlpha = std::exp(-1.0 / (m_release.getNextValue() * 0.001 * m_sampleRate));

            const float inputSample = input[i];

            if (inputSample < m_gainReduction)
                m_gainReduction = m_attackAlpha * m_gainReduction + (1.0f - m_attackAlpha) * inputSample;
            else
                m_gainReduction = m_releaseAlpha * m_gainReduction + (1.0f - m_releaseAlpha) * inputSample;

            output[i] = m_gainReduction;
        }
        return m_smoothBuffer;
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    double m_attackAlpha;
    double m_releaseAlpha;
    float m_gainReduction;

    juce::AudioBuffer<float> m_smoothBuffer;

    juce::SmoothedValue<float> m_attack;
    juce::SmoothedValue<float> m_release;
};
