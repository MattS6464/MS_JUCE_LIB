#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>

#include "../FILTERS/BiquadFilter.h"

class BassMono
{
public:

    // CONSTANTS
    static constexpr double Q = 0.7071067811865476;

    // CONSTRUCTOR & DESTRUCTOR
    BassMono() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f)
    {
    }
    
    ~BassMono() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        for (int i = 0; i < 2; ++i)
        {
            hp[i].init(m_sampleRate, m_numChannels, m_smoothTime);
            hp[i].setType(BiquadFilter::FilterType::highpass);
            hp[i].setQ(Q);
        }

        // Prepare smoothers.
        m_mix.reset(m_sampleRate, m_smoothTime);
        
        reset();
    }

    void reset()
    {
        for (int i = 0; i < 2; ++i)
            hp[i].reset();

        m_mix.setCurrentAndTargetValue(m_mix.getTargetValue());
    }

    // SETTERS
    void setCutoff(float cutoff)
    {
        for (int i = 0; i < 2; ++i)
            hp[i].setCutoff(cutoff);
    }

    void setActiveState(bool state)
    {
        m_mix.setTargetValue(static_cast<float>(state));
    }

    // PROCESS
    void processBlock(juce::AudioBuffer<float>& buffer)
    {        
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        if(!m_mix.getCurrentValue() && !m_mix.isSmoothing())
            return;

        if (numChannels < 2 || numSamples == 0)
            return;

        float* left = buffer.getWritePointer(0);
        float* right = buffer.getWritePointer(1);

        for (int sample = 0; sample < numSamples; ++sample)
        {
            hp[0].updateParameters();
            hp[1].updateParameters();

            const float dryL = left[sample];
            const float dryR = right[sample];

            // Encode Mid/Side.
            const float mid = (dryL + dryR) * 0.5f;
            float side = (dryL - dryR) * 0.5f;

            // High-pass the Side signal.
            for (int stage = 0; stage < 2; ++stage)
                hp[stage].processSample(side);

            // Decode Mid/Side.
            const float wetL = mid + side;
            const float wetR = mid - side;

            // Crossfade between dry and processed signals.
            const float mix = m_mix.getNextValue();

            left[sample] = dryL + mix * (wetL - dryL);
            right[sample] = dryR + mix * (wetR - dryR);
        }
    }

private:

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    juce::SmoothedValue<float> m_mix;

    std::array<BiquadFilter, 2> hp;
};
