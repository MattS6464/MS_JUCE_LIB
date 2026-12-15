#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <algorithm>

class GainCalculator
{
public:

    // CONSTANTS
    static constexpr float MIN_RATIO = 1.0f;
    static constexpr float MAX_RATIO = 20.0f;

    // CONSTRUCTOR & DESTRUCTOR
    GainCalculator() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f)
    {
    }
    
    ~GainCalculator() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, int blockSize, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_blockSize = blockSize;
        m_smoothTime = smoothTime;

        m_gainBuffer.setSize(1, m_blockSize);

        m_knee.reset(m_sampleRate, m_smoothTime);
        m_thresh.reset(m_sampleRate, m_smoothTime);
        m_ratio.reset(m_sampleRate, m_smoothTime);

        reset();
    }

    void reset()
    {
        m_knee.setCurrentAndTargetValue(m_knee.getTargetValue());
        m_thresh.setCurrentAndTargetValue(m_thresh.getTargetValue());
        m_ratio.setCurrentAndTargetValue(m_ratio.getTargetValue());

        m_gainBuffer.clear();   
    }

    // SETTERS
    void setThresh(float thresh)
    {
        m_thresh.setTargetValue(std::clamp(thresh, -120.0f, 0.0f));
    }

    void setRatio(float ratio)
    {
        m_ratio.setTargetValue(std::clamp(ratio, MIN_RATIO, MAX_RATIO));
    }

    void setKnee(float knee)
    {
        m_knee.setTargetValue(std::clamp(knee, 0.0f, 24.0f));
    }

    // PROCESS
    float processSample(float input)
    {
        const float x = 20.0f * std::log10(std::max(std::abs(input), std::pow(10.0f, -120.0f / 20.0f)));

        const float thresh = m_thresh.getNextValue();
        const float ratio = m_ratio.getNextValue();
        const float knee = m_knee.getNextValue();

        const float slope = 1.0f - (1.0f / ratio);
        const float k0 = knee * 0.5f;

        // Hard knee.
        if(knee <= 0.0f)
        {
            if (x <= thresh)
                return 0.0f;

            return (x - thresh) * slope;
        }

        // Below the soft-knee region.
        if (x < thresh - k0)
            return 0.0f;

        // Within the soft-knee region.
        if (x <= thresh + k0)
        {
            const float offset = x - thresh + k0;
            return slope * offset * offset / (2.0f * knee);
        }

        // Above the soft-knee region.
        return (x - thresh) * slope;
    }

    const juce::AudioBuffer<float>& processBlock(const juce::AudioBuffer<float>& envelopeBuffer)
    {
        const int numSamples = envelopeBuffer.getNumSamples();

        const float* envelope = envelopeBuffer.getReadPointer(0);
        float* gain = m_gainBuffer.getWritePointer(0);

        for (int i = 0; i < numSamples; ++i)
            gain[i] = processSample(envelope[i]);
        
        return m_gainBuffer;
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    int m_blockSize;
    float m_smoothTime;

    juce::SmoothedValue<float> m_knee;
    juce::SmoothedValue<float> m_thresh;
    juce::SmoothedValue<float> m_ratio;

    juce::AudioBuffer<float> m_gainBuffer;
};
