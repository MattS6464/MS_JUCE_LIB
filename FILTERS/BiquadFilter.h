#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>

class BiquadFilter
{
public:

    // CONSTANTS
    static constexpr double PI = 3.14159265358979323846;

    // ENUM & PARAMETER STRUCT
    enum class FilterType
    {
        lowpass,
        bandpass,
        highpass,
        notch,
        peak,
        lowshelf,
        highshelf
    };

    struct Parameters
    {
        FilterType type = FilterType::lowpass;
        float cutoff = 20000.0f;
        float Q = 0.707f;
        float gainDB = 0.0f;
    };

    // CONSTRUCTOR & DESTRUCTOR
    BiquadFilter() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f),
        m_maxCutoff(21609.0f),
        parameters{},
        m_a1(0.0),
        m_a2(0.0),
        m_b0(0.0),
        m_b1(0.0),
        m_b2(0.0)
    {
    }
    
    ~BiquadFilter() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_maxCutoff = sampleRate * 0.49;

        // Allocate independent states per channel.
        m_state1.assign(numChannels, 0.0f);
        m_state2.assign(numChannels, 0.0f);
        
        // Prepare smoothers.
        m_cutoff.reset(m_sampleRate, m_smoothTime);
        m_Q.reset(m_sampleRate, m_smoothTime);
        m_gainDB.reset(m_sampleRate, m_smoothTime);

        // Initialise smoothers from stored parameter targets.
        m_type = parameters.type;
        m_cutoff.setCurrentAndTargetValue(parameters.cutoff);
        m_Q.setCurrentAndTargetValue(parameters.Q);
        m_gainDB.setCurrentAndTargetValue(parameters.gainDB);
        
        reset();
    }

    void reset()
    {
        m_cutoff.setCurrentAndTargetValue(m_cutoff.getTargetValue());
        m_Q.setCurrentAndTargetValue(m_Q.getTargetValue());
        m_gainDB.setCurrentAndTargetValue(m_gainDB.getTargetValue());

        std::fill(m_state1.begin(), m_state1.end(), 0.0f);
        std::fill(m_state2.begin(), m_state2.end(), 0.0f);
        
        updateCoefficients();
    }

    // SETTERS
    void setType(FilterType type)
    {
        if (type != m_type)
            m_type = type;
    }

    void setCutoff(float cutoff)
    {
        m_cutoff.setTargetValue(juce::jlimit(10.0f, m_maxCutoff, cutoff));
    }

    void setQ(float Q)
    {
        Q = std::max(Q, 0.0001f);
        m_Q.setTargetValue(Q);
    }

    void setGain(float gainDB)
    {
        m_gainDB.setTargetValue(gainDB);
    }

    // PROCESS
    void processSample(float& x, int channel = 0)
    {
        const float y = m_b0 * x + m_state1[channel];

        m_state1[channel] = m_b1 * x - m_a1 * y + m_state2[channel];
        m_state2[channel] = m_b2 * x - m_a2 * y;

        x = y;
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
        const float Q = m_Q.getNextValue();
        const float gainDB = m_gainDB.getNextValue();

        // Recalculate coefficients only when necessary.
        if (m_type != parameters.type || cutoff != parameters.cutoff 
                || Q != parameters.Q || gainDB != parameters.gainDB)
        {
            parameters.type = m_type;
            parameters.cutoff = cutoff;
            parameters.Q = Q;
            parameters.gainDB = gainDB;

            updateCoefficients();
        }
    }

private:

    // PRIVATE HELPERS  
    void updateCoefficients()
    {
        const double omega = 2.0 * PI * parameters.cutoff / m_sampleRate;
        const double sinOmega = std::sin(omega);
        const double cosOmega = std::cos(omega);

        const double A = std::pow(10.0, parameters.gainDB / 40.0);

        double alpha = 0.0f;
        double beta = 0.0f;

        switch (parameters.type)
        {
            case FilterType::lowpass:
                alpha = sinOmega / (2.0 * parameters.Q);
                setLowpass(alpha, cosOmega);
                break;
                
            case FilterType::highpass:
                alpha = sinOmega / (2.0 * parameters.Q);
                setHighpass(alpha, cosOmega);
                break;
            
            case FilterType::bandpass:
                alpha = sinOmega / (2.0 * parameters.Q);
                setBandpass(alpha, cosOmega);
                break;
            
            case FilterType::notch:
                alpha = sinOmega / (2.0 * parameters.Q);
                setNotch(alpha, cosOmega);
                break;
            
            case FilterType::peak:
                alpha = sinOmega / 2.0 * std::sqrt((A + 1.0 / A) * (1.0 / parameters.Q - 1.0) + 2.0);
                beta = 2.0 * std::sqrt(A) * alpha;
                setPeak(alpha, beta, A, cosOmega);
                break;

            case FilterType::lowshelf:
                alpha = sinOmega / 2.0 * std::sqrt((A + 1.0 / A) * (1.0 / parameters.Q - 1.0) + 2.0);
                beta = 2.0 * std::sqrt(A) * alpha;
                setLowShelf(alpha, beta, A, cosOmega);
                break;

            case FilterType::highshelf:
                alpha = sinOmega / 2.0 * std::sqrt((A + 1.0 / A) * (1.0 / parameters.Q - 1.0) + 2.0);
                beta = 2.0 * std::sqrt(A) * alpha;
                setHighShelf(alpha, beta, A, cosOmega);
                break;
        }
    }

    void setLowpass(double alpha, double cosOmega)
    {
        const double a0 = 1.0 + alpha;
        m_b0 = (1.0 - cosOmega) / 2.0 / a0;
        m_b1 = (1.0 - cosOmega) / a0;
        m_b2 = (1.0 - cosOmega) / 2.0 / a0;
        m_a1 = -2.0 * cosOmega / a0;
        m_a2 = (1.0 - alpha) / a0;
    }

    void setHighpass(double alpha, double cosOmega)
    {
        const double a0 = 1.0 + alpha;
        m_b0 = (1.0 + cosOmega) / 2.0 / a0;
        m_b1 = -(1.0 + cosOmega) / a0;
        m_b2 = (1.0 + cosOmega) / 2.0 / a0;
        m_a1 = -2.0 * cosOmega / a0;
        m_a2 = (1.0 - alpha) / a0;
    }

    void setBandpass(double alpha, double cosOmega)
    {
        const double a0 = 1.0 + alpha;
        m_b0 = alpha / a0;
        m_b1 = 0.0;
        m_b2 = -alpha / a0;
        m_a1 = -2.0 * cosOmega / a0;
        m_a2 = (1.0 - alpha) / a0;
    }

    void setNotch(double alpha, double cosOmega)
    {
        const double a0 = 1.0 + alpha;
        m_b0 = 1.0 / a0;
        m_b1 = -2.0 * cosOmega / a0;
        m_b2 = 1.0 / a0;
        m_a1 = -2.0 * cosOmega / a0;
        m_a2 = (1.0 - alpha) / a0;
    }

    void setPeak(double alpha, double beta, double A, double cosOmega)
    {
        const double a0 = 1.0 + alpha / A;
        m_b0 = (1.0 + alpha * A) / a0;
        m_b1 = -2.0 * cosOmega / a0;
        m_b2 = (1.0 - alpha * A) / a0;
        m_a1 = -2.0 * cosOmega / a0;
        m_a2 = (1.0 - alpha / A) / a0;
    }

    void setLowShelf(double alpha, double beta, double A, double cosOmega)
    {
        const double a0 = (A + 1.0) + (A - 1.0) * cosOmega + beta;
        m_b0 = A * ((A + 1.0) - (A - 1.0) * cosOmega + beta) / a0;
        m_b1 = 2.0 * A * ((A - 1.0) - (A + 1.0) * cosOmega) / a0;
        m_b2 = A * ((A + 1.0) - (A - 1.0) * cosOmega - beta) / a0;
        m_a1 = -2.0 * ((A - 1.0) + (A + 1.0) * cosOmega) / a0;
        m_a2 = ((A + 1.0) + (A - 1.0) * cosOmega - beta) / a0;
    }

    void setHighShelf(double alpha, double beta, double A, double cosOmega)
    {
        const double a0 = (A + 1.0) - (A - 1.0) * cosOmega + beta;
        m_b0 = A * ((A + 1.0) + (A - 1.0) * cosOmega + beta) / a0;
        m_b1 = -2.0 * A * ((A - 1.0) + (A + 1.0) * cosOmega) / a0;
        m_b2 = A * ((A + 1.0) + (A - 1.0) * cosOmega - beta) / a0;
        m_a1 = 2.0 * ((A - 1.0) - (A + 1.0) * cosOmega) / a0;
        m_a2 = ((A + 1.0) - (A - 1.0) * cosOmega - beta) / a0;
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    float m_maxCutoff;

    Parameters parameters;

    FilterType m_type;
    juce::SmoothedValue<float> m_cutoff;
    juce::SmoothedValue<float> m_Q;
    juce::SmoothedValue<float> m_gainDB;

    // Filter coefficients. 
    double m_a1;
    double m_a2;

    double m_b0;
    double m_b1;
    double m_b2;

    std::vector<float> m_state1;
    std::vector<float> m_state2;
};
