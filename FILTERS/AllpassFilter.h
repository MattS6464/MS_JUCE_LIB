#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <array>
#include <algorithm>

// SECOND ORDER ALLPASS CLASS
class SecondOrderAllpassProcess
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    SecondOrderAllpassProcess() : 
        m_a0(0.0),
        m_a1(0.0),
        m_state1(0.0),
        m_state2(0.0)
    {
    }
    
    ~SecondOrderAllpassProcess() = default;

    // INIT & RESET
    void init()
    {
        reset();
    }

    void reset()
    {
        m_state1 = 0.0;
        m_state2 = 0.0;
    }

    // SETTERS
    void setCoefficients(double a0, double a1)
    {
        m_a0 = a0;
        m_a1 = a1;
    }

    // PROCESS
    inline void processSample(float& x)
    {
        const double y = static_cast<double>(x)- m_a1 * m_state1 - m_a0 * m_state2;
        const double output = m_a0 * y + m_a1 * m_state1 + m_state2;

        m_state2 = m_state1;
        m_state1 = y;

        x = static_cast<float>(output);
    }

private:

    // MEMBER VARIABLES
    double m_a0;
    double m_a1;

    double m_state1;
    double m_state2;
};

////////////////////////////////////////////////////////

template <int maxStages = 1>
class AllpassFilter
{
    static_assert(maxStages >= 1, "AllpassFilter requires at least one maximum stage.");

public:

    // CONSTANTS
    static constexpr double PI = 3.14159265358979323846;
    static constexpr double CROSSFADE_TIME = 0.05;

    static constexpr float MIN_CUTOFF = 1.0f;
    static constexpr float MIN_Q = 0.001f;

    // PARAMETER STRUCT
    struct Parameters
    {
        float cutoff = 10000.0f;
        float Q = 0.707f;
        float feedback = 0.0f;
    };

    // TYPE ALIASES
    using channelStages = std::array<SecondOrderAllpassProcess, maxStages>;
    using FilterBank = std::vector<channelStages>;

    // CONSTRUCTOR & DESTRUCTOR
    AllpassFilter() : 
        m_sampleRate(44100.0f),
        m_numChannels(0),
        m_smoothTime(0.02f),
        m_maxCutoff(21609.0f),
        m_numStages(maxStages),
        m_requestedNumStages(maxStages),
        m_transitionTargetStages(maxStages),
        m_activeBank(0),
        m_transitionPosition(0),
        m_transitionLength(0)
    {
    }

    ~AllpassFilter() = default;

    // INIT & RESET
    void init(float sampleRate, int numChannels, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_numChannels = numChannels;
        m_smoothTime = smoothTime;

        m_maxCutoff = sampleRate * 0.49;

        // init and reset the parameter smoothers
        m_cutoff.reset(sampleRate, m_smoothTime);
        m_Q.reset(sampleRate, m_smoothTime);
        m_feedback.reset(sampleRate, m_smoothTime);

        m_cutoff.setCurrentAndTargetValue(parameters.cutoff);
        m_Q.setCurrentAndTargetValue(parameters.Q);
        m_feedback.setCurrentAndTargetValue(parameters.feedback);

        // resize the filter bank and feedback state
        for (std::size_t bank = 0; bank < 2; ++bank)
        {
            m_channelAP[bank].resize(m_numChannels);
            m_feedbackState[bank].assign(m_numChannels, 0.0);

            for (auto& channel : m_channelAP[bank])
            {
                for (auto& stage : channel)
                    stage.init();
            }
        }

        // Initialise stage count.
        m_numStages = maxStages;
        m_requestedNumStages = maxStages;
        m_transitionTargetStages = maxStages;

        // Initialise transition state.
        m_activeBank = 0;
        m_transitionPosition = 0;
        m_transitionLength = 0;


        updateCoefficients();
    }

    void reset()
    {
        // reset each stage
        for (auto& bank : m_channelAP)
        {
            for (auto& channel : bank)
            {
                for (auto& stage : channel)
                    stage.reset();
            }
        }

        // reset the feedback state
        for (auto& state : m_feedbackState)
            std::fill(state.begin(), state.end(), 0.0);

        m_cutoff.setCurrentAndTargetValue(m_cutoff.getTargetValue());
        m_Q.setCurrentAndTargetValue(m_Q.getTargetValue());
        m_feedback.setCurrentAndTargetValue(m_feedback.getTargetValue());

        // reset the transition state
        m_transitionPosition = 0;
        m_transitionLength = 0;

        m_numStages = m_requestedNumStages;
        m_transitionTargetStages = m_numStages;

    }

    // SETTERS
    void setCutoff(float cutoff)
    {
        m_cutoff.setTargetValue(std::clamp(cutoff, MIN_CUTOFF, m_maxCutoff));
    }

    void setQ(float Q)
    {
        m_Q.setTargetValue(std::max(Q, MIN_Q));
    }

    void setFeedback(float feedback)
    {
        m_feedback.setTargetValue(std::clamp(feedback, -0.999f, 0.999f));
    }

    void setNumStages(int stages)
    {
        m_requestedNumStages = std::clamp(stages, 0, maxStages);
    }

    // PROCESS
    void processSample(float& x, int channel = 0)
    {
        // Process through the active bank.
        const float currentOutput = processBank(m_activeBank, m_numStages, channel, x);

        // Handle stage transition if necessary.
        if (m_transitionLength > 0)
        {
            const int newBank = 1 - m_activeBank;

            const float mix = (m_transitionLength <= 1) ? 1.0f
                : static_cast<float>(m_transitionPosition) / static_cast<float>(m_transitionLength - 1);

            const float newOutput = processBank(newBank, m_transitionTargetStages, channel, x);

            x = currentOutput + mix * (newOutput - currentOutput);

            // Advance transition only after the final channel.
            if (channel == m_numChannels - 1)
            {
                ++m_transitionPosition;

                if (m_transitionPosition >= m_transitionLength)
                {
                    m_activeBank = newBank;
                    m_numStages = m_transitionTargetStages;

                    m_transitionPosition = 0;
                    m_transitionLength = 0;
                }
            }
        }
        else
            x = currentOutput;
    }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();

        for (int sample = 0; sample < numSamples; ++sample)
        {
            // Check whether a new stage transition is required.
            if (m_transitionLength == 0)
            {
                const int requestedStages = m_requestedNumStages;

                if (requestedStages != m_numStages)
                    startTransition(requestedStages);
            }

            // Update parameters once per sample.
            updateParameters();

            // Process each channel.
            for (int channel = 0; channel < numChannels; ++channel)
            {
                float* channelData = buffer.getWritePointer(channel);
                processSample(channelData[sample], channel);
            }
        }
    }

    // UPDATE
    void updateParameters()
    {
        // Advance smoothers at sample rate.
        const float cutoff = m_cutoff.getNextValue();
        const float Q = m_Q.getNextValue();

        parameters.feedback = m_feedback.getNextValue();

        // Recalculate coefficients only when necessary.
        if (cutoff != parameters.cutoff || Q != parameters.Q)
        {
            parameters.cutoff = cutoff;
            parameters.Q = Q;

            updateCoefficients();
        }
    }

private:

    // PRIVATE HELPERS  
    void updateCoefficients()
    {
        const double omega = 2.0 * PI * static_cast<double>(parameters.cutoff) / m_sampleRate;

        const double cosw = std::cos(omega);
        const double sinw = std::sin(omega);

        const double alpha = sinw / (2.0 * static_cast<double>(parameters.Q));

        const double a = 1.0 + alpha;

        m_a0 = (1.0 - alpha) / a;
        m_a1 = -2.0 * cosw / a;
    }

    void startTransition(int requestedStages)
    {
        const int inactiveBank = 1 - m_activeBank;

         // copy the active bank's state to the inactive bank
        for (std::size_t channel = 0; channel < m_channelAP[m_activeBank].size(); ++channel)
        {
            m_channelAP[inactiveBank][channel] = m_channelAP[m_activeBank][channel];
            m_feedbackState[inactiveBank][channel] = m_feedbackState[m_activeBank][channel];
        }

        // set the target number of stages and reset the transition position
        m_transitionTargetStages = std::min(requestedStages, maxStages);
        m_transitionPosition = 0;
        m_transitionLength = std::max(1, static_cast<int>(m_sampleRate * CROSSFADE_TIME));
    }

    float processBank(std::size_t bank, std::size_t numStages, int channel, float input)
    {
        // bank and channel independent feedback
        float x = input + parameters.feedback * m_feedbackState[bank][channel];

        // process the stages for each bank and channel
        for (std::size_t stage = 0; stage < numStages; ++stage)
        {
            auto& ap = m_channelAP[bank][channel][stage];
            ap.setCoefficients(m_a0, m_a1);
            ap.processSample(x);
        }

        // store the bank and channel independent feedback state for the next sample
        m_feedbackState[bank][channel] = x;

        return x;
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    int m_numChannels;
    float m_smoothTime;

    float m_maxCutoff;

    Parameters parameters;

    juce::SmoothedValue<float> m_cutoff;
    juce::SmoothedValue<float> m_Q;
    juce::SmoothedValue<float> m_feedback;

    double m_a0 = 0.0;
    double m_a1 = 0.0;

    std::array<FilterBank, 2> m_channelAP;
    std::array<std::vector<float>, 2> m_feedbackState;

    int m_transitionTargetStages;
    int m_activeBank;
    int m_transitionPosition;
    int m_transitionLength;

    int m_numStages;
    int m_requestedNumStages;
};