#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <algorithm>
#include <vector>

class SoftClip
{
public:
    // CONSTANTS
    static constexpr double EPSILON = 0.000001;
    static constexpr double TANH_1 = 0.761594156;

    // CONSTRUCTOR & DESTRUCTOR
    SoftClip() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_blockSize(128),
        m_smoothTime(0.02f),
        m_oversampleFactor(1)
    {
    }
    
    ~SoftClip() = default;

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

        m_bias.reset(m_sampleRate, m_smoothTime);

        reset();
    }

    void reset()
    {
        std::fill(m_prevX.begin(), m_prevX.end(), 0.0);

        m_bias.setCurrentAndTargetValue(m_bias.getTargetValue());

        if (m_oversampling)
            m_oversampling->reset();
    }

    // SETTERS
    void setBias(float bias)
    {
        m_bias.setTargetValue(juce::jlimit(0.0f, 1.0f, bias););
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
        const double inputX = static_cast<double>(x + m_bias.getCurrentValue());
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
        m_bias.getNextValue();
    }

private:

    // PRIVATE HELPERS
    double fx(double x) const
    {
        return std::tanh(x) / TANH_1;
    }

    double Fx(double x) const
    {
        return std::log(std::cosh(x)) / TANH_1;
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_blockSize;
    int m_numChannels;
    int m_oversampleFactor;
    float m_smoothTime;

    std::vector<double> m_prevX;

    juce::SmoothedValue<float> m_bias;

    std::unique_ptr<juce::dsp::Oversampling<float>> m_oversampling;
};
