#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>

template<std::size_t Order>
class SVF
{
    static_assert(Order > 0, "Filter order must be greater than zero.");

public:

    // CONSTANTS
    static constexpr double PI = 3.14159265358979323846;
    static constexpr float MIN_RES = 0.5f;
    static constexpr float MAX_RES = 20.0f;

    // ENUM & PARAMETER STRUCT
    enum class FilterType
    {
        lowpass,
        bandpass,
        highpass
    };

    struct Parameters
    {
        float cutoff = 20000.0f;
        float resonance = 0.707f;
        float type = 0.0f;
    };

    // CONSTRUCTOR & DESTRUCTOR
    SVF() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f),
        m_maxCutoff(21609.0f),
        m_k(1.0),
        m_a1(0.0),
        m_a2(0.0),
        m_a3(0.0)
    {
    }
    
    ~SVF() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_maxCutoff = sampleRate * 0.49;

        // Allocate independent states per channel.
        m_state1.resize(numChannels);
        m_state2.resize(numChannels);

        // Prepare smoothers.
        m_cutoff.reset(sampleRate, m_smoothTime);
        m_resonance.reset(sampleRate, m_smoothTime);
        m_type.reset(sampleRate, m_smoothTime);

        // Initialise smoothers from stored parameter targets.
        m_cutoff.setCurrentAndTargetValue(parameters.cutoff);
        m_resonance.setCurrentAndTargetValue(parameters.resonance);
        m_type.setCurrentAndTargetValue(parameters.type);
        
        reset();
    }

    void reset()
    {
        m_cutoff.setCurrentAndTargetValue(m_cutoff.getTargetValue());
        m_resonance.setCurrentAndTargetValue(m_resonance.getTargetValue());
        m_type.setCurrentAndTargetValue(m_type.getTargetValue());

        for (auto& channelStates : m_state1)
            channelStates.fill(0.0f);

        for (auto& channelStates : m_state2)
            channelStates.fill(0.0f);

        updateCoefficients();
    }

    // SETTERS
    void setCutoff(float cutoff)
    {
        m_cutoff.setTargetValue(juce::jlimit(10.0f, m_maxCutoff, cutoff));
    }

    void setResonance(float resonance)
    {
        resonance = juce::jlimit(0.0f, 1.0f, resonance);
        m_resonance.setTargetValue(MIN_RES * std::pow(MAX_RES / MIN_RES, resonance));
    }

    // 0 = LP, 0.5 = BP, 1 = HP.
    void setType(float type)
    {
        type = juce::jlimit(0.0f, 1.0f, type);
        m_type.setTargetValue(type);
    }

    void setType(FilterType type)
    {
        switch (type)
        {
            case FilterType::lowpass:
                setType(0.0f);
                break;

            case FilterType::bandpass:
                setType(0.5f);
                break;

            case FilterType::highpass:
                setType(1.0f);
                break;
        }
    }

    // PROCESS
    void processSample(float& x, int channel = 0)
    {
        for (int stage = 0; stage < Order; ++stage)
        {
            const float input = x;

            // State-variable filter calculations.
            const float v3 = input - m_state2[channel][stage];

            const float band = m_a1 * m_state1[channel][stage] + m_a2 * v3;
            const float low = m_state2[channel][stage] + m_a2 * m_state1[channel][stage] + m_a3 * v3;

            // Update integrator states.
            m_state1[channel][stage] = 2.0f * band - m_state1[channel][stage];
            m_state2[channel][stage] = 2.0f * low - m_state2[channel][stage];

            // Calculate high-pass output.
            const float high = input - m_k * band - low;

            // Morph between filter types.
            const float type = m_type.getCurrentValue();

            if (type <= 0.5f)
            {
                const float mix = type * 2.0f;
                x = low + mix * (band - low);
            }
            else
            {
                const float mix = (type - 0.5f) * 2.0f;
                x = band + mix * (high - band);
            }
        }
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
                float* data = buffer.getWritePointer(channel);
                processSample(data[sample], channel);
            }
        }
    }

    // UPDATE
    void updateParameters()
    {
        // Advance smoothers at sample rate.
        const float cutoff = m_cutoff.getNextValue();
        const float resonance = m_resonance.getNextValue();
        m_type.getNextValue();

        // Recalculate coefficients only when necessary.
        if (cutoff != parameters.cutoff || resonance != parameters.resonance)
        {
            parameters.cutoff = cutoff;
            parameters.resonance = resonance;

            updateCoefficients();
        }
    }

private:

    // PRIVATE HELPERS  
    void updateCoefficients()
    {
        const double g = std::tan(PI * static_cast<double>(parameters.cutoff) / m_sampleRate);

        const double stageQ = std::pow(static_cast<double>(parameters.resonance), 
                                1.0 / static_cast<double>(Order));

        m_k = 1.0 / stageQ;

        m_a1 = 1.0 / (1.0 + g * (g + m_k));
        m_a2 = g * m_a1;
        m_a3 = g * m_a2;
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    float m_maxCutoff;

    Parameters parameters;

    std::vector<std::array<float, Order>> m_state1;
    std::vector<std::array<float, Order>> m_state2;

    juce::SmoothedValue<float> m_cutoff;
    juce::SmoothedValue<float> m_resonance;
    juce::SmoothedValue<float> m_type;

    // Filter coefficients. 
    double m_k;
    double m_a1;
    double m_a2;
    double m_a3;
};
