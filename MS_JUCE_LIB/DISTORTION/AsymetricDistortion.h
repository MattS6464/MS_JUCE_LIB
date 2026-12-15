#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <algorithm>
#include <vector>

class AsymetricDistortion
{
public:
    // CONSTANTS
    static constexpr double EPSILON = 0.000001;

    // CONSTRUCTOR & DESTRUCTOR
    AsymetricDistortion() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f)
    {
    }
    
    ~AsymetricDistortion() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;
        
        m_prevX.assign(numChannels, 0.0);

        m_curveFactor.reset(m_sampleRate, m_smoothTime);
        m_asymmetryFactor.reset(m_sampleRate, m_smoothTime);

        reset();
    }

    void reset()
    {
        std::fill(m_prevX.begin(), m_prevX.end(), 0.0);

        m_asymmetryFactor.setCurrentAndTargetValue(m_asymmetryFactor.getTargetValue());
        m_curveFactor.setCurrentAndTargetValue(m_curveFactor.getTargetValue());
    }

    // SETTERS
    void setCurveFactor(float curveFactor)
    {
        curveFactor = juce::jlimit(0.0f, 1.0f, curveFactor);
        float c = curveFactor * 10.0f + 1.0f;
        m_curveFactor.setTargetValue(c);
    }

    void setAsymmetryFactor(float asymmetryFactor)
    {
        asymmetryFactor = juce::jlimit(0.0f, 1.0f, asymmetryFactor);
        m_asymmetryFactor.setTargetValue(asymmetryFactor);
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
        m_curveFactor.getNextValue();
        m_asymmetryFactor.getNextValue();
    }

private:

    // PRIVATE HELPERS
    double fx(double x) const
    {
        if (x >= 0.0)
            return -std::expm1(-m_curveFactor.getCurrentValue() * x);
        
        return std::expm1(m_asymmetryFactor.getCurrentValue() * m_curveFactor.getCurrentValue() * x);
    }

    double Fx(double x) const
    {
        const double curve = m_curveFactor.getCurrentValue();
        const double asym = m_asymmetryFactor.getCurrentValue();

        if (x >= 0.0)
            return x + std::expm1(-curve * x) / curve;

        return std::expm1(asym * curve * x) / (asym * curve) - x;
    }
    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    std::vector<double> m_prevX;

    juce::SmoothedValue<float> m_curveFactor;
    juce::SmoothedValue<float> m_asymmetryFactor;
};
