#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <algorithm>

class RMSEnvelopeFollower
{
public:

    // CONSTANTS
    static constexpr double ATTACK_MS = 1.0;
    static constexpr double RELEASE_MS = 40.0;

    // CONSTRUCTOR & DESTRUCTOR
    RMSEnvelopeFollower() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_attackAlpha(1.0),
        m_releaseAlpha(1.0),
        m_rmsEnvelope(0.0)
    {
    }
    
    ~RMSEnvelopeFollower() = default;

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
        m_rmsEnvelope = 0.0f;
    }

    // PROCESS
    const juce::AudioBuffer<float>& processBlock(const juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        float* output = m_envelopeBuffer.getWritePointer(0);

        for (int i = 0; i < numSamples; ++i)
        {
            float meanSquare = 0.0f;

            // Calculate mean square across all channels
            for (int channel = 0; channel < numChannels; ++channel)
            {
                const float input = buffer.getSample(channel, i);
                meanSquare += input * input;
            }

            meanSquare /= static_cast<float>(numChannels);

            // Apply attack/release smoothing to squared signal
            if (meanSquare > m_rmsEnvelope)
                m_rmsEnvelope = m_attackAlpha * m_rmsEnvelope + (1.0 - m_attackAlpha) * meanSquare;
            else
                m_rmsEnvelope = m_releaseAlpha * m_rmsEnvelope + (1.0 - m_releaseAlpha) * meanSquare;

            // Convert mean square back to RMS amplitude
            output[i] = std::sqrt(m_rmsEnvelope);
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
    float m_rmsEnvelope;

    juce::AudioBuffer<float> m_envelopeBuffer;
};
