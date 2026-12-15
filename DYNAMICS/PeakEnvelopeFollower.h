#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <algorithm>

class PeakEnvelopeFollower
{
public:

    // CONSTANTS
    static constexpr double ATTACK_MS = 1.0;
    static constexpr double RELEASE_MS = 40.0;

    // CONSTRUCTOR & DESTRUCTOR
    PeakEnvelopeFollower() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_attackAlpha(1.0),
        m_releaseAlpha(1.0),
        m_peakEnvelope(0.0)
    {
    }
    
    ~PeakEnvelopeFollower() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, int blockSize)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;

        m_envelopeBuffer.setSize(1, blockSize);

        m_attackAlpha = std::exp(-1.0 / (ATTACK_MS * 0.001 * m_sampleRate));
        m_releaseAlpha = std::exp(-1.0 / (RELEASE_MS * 0.001 * m_sampleRate));

        reset();
    }

    void reset()
    {
        m_envelopeBuffer.clear();   
        m_peakEnvelope = 0.0f;
    }

    // PROCESS
    const juce::AudioBuffer<float>& processBlock(const juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        float* output = m_envelopeBuffer.getWritePointer(0);

        for (int i = 0; i < numSamples; ++i)
        {
            float peak = 0.0f;

            // store the peak value across all channels
            for (int channel = 0; channel < numChannels; ++channel)
                peak = std::max(peak, std::abs(buffer.getSample(channel, i)));

            // smooth the peak value using attack and release coefficients
            if (peak > m_peakEnvelope)
                m_peakEnvelope = m_attackAlpha * m_peakEnvelope + (1.0 - m_attackAlpha) * peak;
            else
                m_peakEnvelope = m_releaseAlpha * m_peakEnvelope + (1.0 - m_releaseAlpha) * peak;
            
            output[i] = m_peakEnvelope;
        }

        return m_envelopeBuffer;
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    double m_attackAlpha;
    double m_releaseAlpha;
    float m_peakEnvelope;

    juce::AudioBuffer<float> m_envelopeBuffer;
};
