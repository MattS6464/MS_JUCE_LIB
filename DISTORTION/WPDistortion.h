#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <memory>
#include <algorithm>
#include <vector>

#include "ConductionCompression.h"

class WPDistortion
{
public:
    // CONSTANTS
    static constexpr double EPSILON = 0.000001;

    // STRUCTS
    struct Parameters
    {
        float thresh = 1.5f;
        float clipPositive = 4.0f;
        float clipNegative = -1.5f;
        float k = 1.0f;
        float offset = 1.0f;
    };

    // CONSTRUCTOR & DESTRUCTOR
    WPDistortion() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_blockSize(128),
        m_smoothTime(0.02f),
        m_oversampleFactor(1)
    {
    }
    
    ~WPDistortion() = default;

    // INIT & RESET
    void init(float sampleRate, int blockSize, int numChannels, float smoothTime, int oversampleExponent)
    {
        m_sampleRate = sampleRate;
        m_blockSize = blockSize;
        m_numChannels = numChannels;
        m_oversampleFactor = 1 << oversampleExponent;
        m_smoothTime = smoothTime;
        
        m_prevX.assign(numChannels, 0.0);

        m_oversampling =
            std::make_unique<juce::dsp::Oversampling<float>>(
                m_numChannels,
                oversampleExponent,
                juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
                true,
                true
            );

        m_oversampling->initProcessing(static_cast<size_t>(m_blockSize));

        comp.init(m_sampleRate * m_oversampleFactor, m_numChannels, m_smoothTime);

        m_thresh.reset(m_sampleRate, m_smoothTime);
        m_clipPositive.reset(m_sampleRate, m_smoothTime);
        m_clipNegative.reset(m_sampleRate, m_smoothTime);
        m_k.reset(m_sampleRate, m_smoothTime);
        m_offset.reset(m_sampleRate, m_smoothTime);

        m_currentParameter = m_defaultParameter;

        m_thresh.setCurrentAndTargetValue(m_defaultParameter.thresh);
        m_clipPositive.setCurrentAndTargetValue(m_defaultParameter.clipPositive);
        m_clipNegative.setCurrentAndTargetValue(m_defaultParameter.clipNegative);
        m_k.setCurrentAndTargetValue(m_defaultParameter.k);
        m_offset.setCurrentAndTargetValue(m_defaultParameter.offset);

        updateCoefficients();

        reset();
    }

    void reset()
    {
        // clear previous state
        std::fill(m_prevX.begin(), m_prevX.end(), m_currentParameter.offset);

        comp.reset();

        if (m_oversampling)
            m_oversampling->reset();
    }

    // SETTERS
    void setDefaultParameters()
    {
        m_thresh.setTargetValue(m_defaultParameter.thresh);
        m_clipPositive.setTargetValue(m_defaultParameter.clipPositive);
        m_clipNegative.setTargetValue(m_defaultParameter.clipNegative);
        m_k.setTargetValue(m_defaultParameter.k);
        m_offset.setTargetValue(m_defaultParameter.offset);
    }
    void setThresh(float thresh)
    {
        m_thresh.setTargetValue(thresh);
    }

    void setCompThresh(float thresh)
    {
        comp.setThresh(thresh);
    }

    void setClipPositive(float clipPositive)
    {
        m_clipPositive.setTargetValue(clipPositive);
    }

    void setClipNegative(float clipNegative)
    {
        m_clipNegative.setTargetValue(clipNegative);
    }

    void setK(float k)
    {
        m_k.setTargetValue(k);
    }

    void setOffset(float offset)
    {
        m_offset.setTargetValue(offset);
    }

    // GETTERS
    int getLatencyInSamples() const
    {
        if (!m_oversampling)
            return 0;

        return m_oversampling->getLatencyInSamples();
    }

    // PROCESS
    void processSample(float& x, int channel = 0)
    {
        comp.processSample(x, channel);
        
        const double inputX = static_cast<double>(x + m_currentParameter.offset);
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
        if (!m_oversampling)
            return;

        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        juce::dsp::AudioBlock<float> inputBlock(buffer);
        auto oversampledBlock = m_oversampling->processSamplesUp(inputBlock);

        for (int inputSample = 0; inputSample < numSamples; ++inputSample)
        {
            updateParameters();

            const int firstOversampledSample = inputSample * m_oversampleFactor;
            const int lastOversampledSample = firstOversampledSample + m_oversampleFactor;

            for (int sample = firstOversampledSample; sample < lastOversampledSample; ++sample)
            {
                comp.updateParameters();

                for (int channel = 0; channel < numChannels; ++channel)
                {
                    float* channelData = oversampledBlock.getChannelPointer(channel);
                    processSample(channelData[sample], channel);
                }
            }
        }
        m_oversampling->processSamplesDown(inputBlock);
    }

    // PUBLIC HELPERS
    void updateParameters()
    {
        // Retrieve smoothed parameter values.
        const float thresh = m_thresh.getNextValue();
        const float clipPositive = m_clipPositive.getNextValue();
        const float clipNegative = m_clipNegative.getNextValue();
        const float k = m_k.getNextValue();
        const float offset = m_offset.getNextValue();

        // Check for changes.
        const bool threshChanged = thresh != m_currentParameter.thresh;
        const bool clipPositiveChanged = clipPositive != m_currentParameter.clipPositive;
        const bool clipNegativeChanged = clipNegative != m_currentParameter.clipNegative;
        const bool kChanged = k != m_currentParameter.k;

        // Update current parameters.
        m_currentParameter.thresh = thresh;
        m_currentParameter.clipPositive = clipPositive;
        m_currentParameter.clipNegative = clipNegative;
        m_currentParameter.k = k;
        m_currentParameter.offset = offset;

        // Recalculate coefficients only when necessary.
        if (threshChanged || clipPositiveChanged || clipNegativeChanged || kChanged)
            updateCoefficients();
    }

private:

    // PRIVATE HELPERS
    void updateCoefficients()
    {
        // Positive clipping coefficients.
        m_clipPosDelta = m_currentParameter.clipPositive - m_currentParameter.thresh;

        m_clipPosDeltaSquared = m_clipPosDelta * m_clipPosDelta;
        m_clipPosDeltaFourth = m_clipPosDeltaSquared * m_clipPosDeltaSquared;

        if (m_currentParameter.clipPositive > 1.0f)
        {
            m_FclipPos = m_currentParameter.thresh * m_currentParameter.clipPositive
                + 0.75 * m_clipPosDeltaSquared - m_clipPosDeltaSquared / 8.0
                - (m_currentParameter.thresh * m_currentParameter.thresh) / 2.0;
        }
        else
        {
            m_FclipPos =
                m_currentParameter.thresh * m_currentParameter.clipPositive
                + 0.75 * m_clipPosDelta * m_clipPosDeltaSquared
                - (m_clipPosDelta / 8.0) * m_clipPosDeltaFourth
                - (m_currentParameter.thresh * m_currentParameter.thresh) / 2.0;
        }

        // Negative clipping coefficients.
        m_clipNegAbs = std::abs(m_currentParameter.clipNegative);
        m_clipNegAbsSquared = m_clipNegAbs * m_clipNegAbs;

        // Hyperbolic tangent coefficients.
        m_tanhK = std::tanh(m_currentParameter.k);
        m_kTanhK = m_currentParameter.k * m_tanhK;
        m_lnCoshK = std::log(std::cosh(m_currentParameter.k));

        // Negative clipping antiderivative coefficient.
        if (m_currentParameter.clipNegative < -1.0f)
            m_FclipNeg = m_clipNegAbsSquared / m_kTanhK * m_lnCoshK;
        else
        {
            m_FclipNeg = m_clipNegAbs / m_kTanhK
                * std::log(std::cosh(m_currentParameter.k * m_currentParameter.clipNegative));
        }
    }

    double fx(double x) const
    {
        if (x > m_currentParameter.thresh)
        {
            if (x > m_currentParameter.clipPositive)
                return m_currentParameter.clipPositive;

            if (m_currentParameter.clipPositive > 1.0f)
            {
                return m_currentParameter.thresh + 1.5 * (x - m_currentParameter.thresh)
                    - std::pow(x - m_currentParameter.thresh, 3.0) / (2.0 * m_clipPosDeltaSquared);
            }
            else
            {
                return m_currentParameter.thresh + (m_clipPosDelta / 2.0)
                    * (3.0 * (x - m_currentParameter.thresh) - std::pow(x - m_currentParameter.thresh, 3.0));
            }
        }

        if (x > 0.0)
            return x;

        if (x < m_currentParameter.clipNegative)
            return m_currentParameter.clipNegative;

        if (m_currentParameter.clipNegative < -1.0f)
        {
            return m_clipNegAbs / m_tanhK * std::tanh(m_currentParameter.k * x / m_clipNegAbs);
        }

        return m_clipNegAbs / m_tanhK * std::tanh(m_currentParameter.k * x);
    }
    

    double Fx(double x) const
    {
        if (x > m_currentParameter.thresh)
        {
            if (x > m_currentParameter.clipPositive)
                return m_FclipPos + m_currentParameter.clipPositive * (x - m_currentParameter.clipPositive);

            if (m_currentParameter.clipPositive > 1.0f)
            {
                return m_currentParameter.thresh * x + 0.75 * std::pow(x - m_currentParameter.thresh, 2.0)
                    - std::pow(x - m_currentParameter.thresh, 4.0) / (8.0 * m_clipPosDeltaSquared)
                    - (m_currentParameter.thresh * m_currentParameter.thresh) / 2.0;
            }

            return m_currentParameter.thresh * x + 0.75 * m_clipPosDelta
                * std::pow(x - m_currentParameter.thresh, 2.0) - (m_clipPosDelta / 8.0)
                * std::pow(x - m_currentParameter.thresh, 4.0)
                - (m_currentParameter.thresh * m_currentParameter.thresh) / 2.0;
        }

        if (x > 0.0)
            return 0.5 * x * x;

        if (x < m_currentParameter.clipNegative)
            return m_FclipNeg + m_currentParameter.clipNegative* (x - m_currentParameter.clipNegative);

        if (m_currentParameter.clipNegative < -1.0f)
        {
            return m_clipNegAbsSquared / m_kTanhK 
                * std::log(std::cosh(m_currentParameter.k * x / m_clipNegAbs));
        }

        return m_clipNegAbs / m_kTanhK* std::log(std::cosh(m_currentParameter.k * x));
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_blockSize;
    int m_numChannels;
    int m_oversampleFactor;
    float m_smoothTime;

    Parameters m_currentParameter, m_defaultParameter;
    ConductionCompression comp;

    std::unique_ptr<juce::dsp::Oversampling<float>> m_oversampling;

    std::vector<double> m_prevX;

    juce::SmoothedValue<float> m_thresh;
    juce::SmoothedValue<float> m_clipPositive;
    juce::SmoothedValue<float> m_clipNegative;
    juce::SmoothedValue<float> m_k;
    juce::SmoothedValue<float> m_offset;

    // coefficients
    double m_clipPosDelta = 0.0;
    double m_clipPosDeltaSquared = 0.0;
    double m_clipPosDeltaFourth = 0.0;
    double m_clipNegAbs = 0.0;
    double m_clipNegAbsSquared = 0.0;
    double m_tanhK = 0.0;
    double m_kTanhK = 0.0;
    double m_lnCoshK = 0.0;
    double m_FclipPos = 0.0;
    double m_FclipNeg = 0.0;
};
