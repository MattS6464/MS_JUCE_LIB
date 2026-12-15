#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <algorithm>
#include <vector>

class ConductionCompression
{
public:
    // CONSTANTS
    static constexpr double EPSILON = 0.000001;

    // CONSTRUCTOR & DESTRUCTOR
    ConductionCompression() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f)
    {
    }
    
    ~ConductionCompression() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;
        
        m_prevX.assign(numChannels, 0.0);

        m_thresh.reset(m_sampleRate, m_smoothTime);

        m_thresh.setCurrentAndTargetValue(1.5f);

        reset();
    }

    void reset()
    {
        std::fill(m_prevX.begin(), m_prevX.end(), 0.0);

        m_thresh.setCurrentAndTargetValue(m_thresh.getTargetValue());
    }

    // SETTERS
    void setThresh(float thresh)
    {
        m_thresh.setTargetValue(thresh);
    }

    // PROCESS
    void processSample(float& x, int channel = 0)
    {
        const double inputX = static_cast<double>(x);
        const double previousX = m_prevX[channel];

        // Both antiderivatives use the same current curve.
        const double inputFx = Fx(inputX);
        const double previousFx = Fx(previousX);

        const double delta = inputX - previousX;

        if (std::abs(delta) > EPSILON)
            x = (inputFx - previousFx) / delta;
        else
            x = fx(0.5 * (inputX + previousX));

        // Update previous state
        m_prevX[channel] = inputX;
    }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        for (int sample = 0; sample < numSamples; ++sample)
        {
            updateParameters();

            for (int channel = 0; channel < numChannels; ++channel)
            {
                float& x = buffer.getWritePointer(channel)[sample];
                processSample(x, channel);
            }
        }
    }

    // PUBLIC HELPERS
    void updateParameters()
    {
        m_thresh.getNextValue();
    }

private:

    // PRIVATE HELPERS
    double fx(double x) const
    {
        const double thresh = m_thresh.getCurrentValue();

        if (x <= thresh)
            return x;

        const double clipDelta = x - thresh;

        const double compressionFactor = 0.4548416 + 0.5451584
            * std::exp(-0.3241584 * clipDelta);

        return x * compressionFactor;
    }

    double Fx(double x) const
    {
        const double thresh = m_thresh.getCurrentValue();

        if (x <= thresh)
            return x * x * 0.5;

        const double exponential = std::exp(-0.3241584 * (x - thresh));
        const double term = x / 0.3241584 + 1.0 / (0.3241584 * 0.3241584);
        const double threshTerm = thresh / 0.3241584 + 1.0 / (0.3241584 * 0.3241584);

        return 0.2274208 * x * x - 0.5451584 * exponential * term
            + 0.2725792 * thresh * thresh + 0.5451584 * threshTerm;
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    std::vector<double> m_prevX;

    juce::SmoothedValue<float> m_thresh;
};
