#pragma once

#include <JuceHeader.h>
#include <cmath>

class PhaseIncrementer
{
public:

    // CONSTANTS
    static constexpr double beatMultipliers[9] =
    {
        1.0 / 8.0,  // 1/32
        1.0 / 4.0,  // 1/16
        1.0 / 2.0,  // 1/8
        1.0,        // 1/4
        2.0,        // 1/2
        4.0,        // 1/1
        8.0,        // 2 bars
        16.0,       // 4 bars
        32.0        // 8 bars
    };
    
    // ENUMS
    enum class Mode
    {
        free,
        straight,
        dotted,
        triplet
    };

    enum class SyncRate
    {
        thirty_second,
        sixteenth,
        eighth,
        quarter,
        half,
        whole,
        two_bars,
        four_bars,
        eight_bars
    };

    // CONSTRUCTOR & DESTRUCTOR
    PhaseIncrementer() : 
        m_sampleRate(44100.0f),
        m_smoothTime(0.02f),
        m_currentPhase(0.0f),
        m_phaseOffset(0.0f),
        m_tempo(120.0f),
        m_freeRate(0.5f),
        m_syncMode(Mode::straight),
        m_syncRate(SyncRate::quarter)
    {   
    }
    
    ~PhaseIncrementer() = default;

    // INIT & RESET
    void init(float sampleRate, float smoothTime)
    {
        m_sampleRate = sampleRate;
        m_smoothTime = smoothTime;

        m_rateHz.reset(m_sampleRate, m_smoothTime);
        
        reset();
    }

    void reset()
    {
        m_currentPhase = 0.0f;
    }

    // SETTERS
    void setTempo(float tempo)
    {
        m_tempo = std::max(tempo, 0.0f);
        updateRate();
    }

    void setRateMode(int rateMode)
    {
        setRateMode(static_cast<Mode>(rateMode));
    }

    void setRateMode(Mode rateMode)
    {
        m_syncMode = rateMode;
        updateRate();
    }

    void setRateHz(float rateHz)
    {
        m_freeRate = rateHz;
        updateRate();
    }

    void setRateSync(int syncRate)
    {
        syncRate = std::clamp(syncRate, 0, 8);
        setRateSync(static_cast<SyncRate>(syncRate));
    }

    void setRateSync(SyncRate syncRate)
    {
        m_syncRate = syncRate;   
        updateRate();
    }

    void setPhaseOffset(float phaseOffset)
    {
        m_phaseOffset = std::clamp(phaseOffset, 0.0f, 1.0f);
    }

    // GETTERS
    double getPhase()
    {
        m_currentPhase += m_rateHz.getNextValue() / m_sampleRate;
        m_currentPhase -= std::floor(m_currentPhase);

        double phase = m_currentPhase + m_phaseOffset;
        phase -= std::floor(phase);

    return phase;
    }

private:

    // PRIVATE HELPERS
    void updateRate()
    {
        if (m_syncMode == Mode::free)
        {
            m_rateHz.setTargetValue(m_freeRate);
            return;
        }

        double modeMultiplier = 1.0;

        switch(m_syncMode)
        {
            case Mode::straight:
                modeMultiplier = 1.0;
                break;

            case Mode::dotted:
                modeMultiplier = 1.5;
                break;

            case Mode::triplet:
                modeMultiplier = 2.0 / 3.0;
                break;

            default:
                return;
        }

        double beatDuration = 60.0 / m_tempo;
        double beatMultiplier = beatMultipliers[static_cast<int>(m_syncRate)];

        const double durationSeconds = beatDuration * beatMultiplier * modeMultiplier;

        m_rateHz.setTargetValue(1.0 / durationSeconds);
    }

    // MEMBER VARIABLES
    float m_sampleRate;
    float m_smoothTime;

    double m_currentPhase;
    float m_phaseOffset;
    float m_tempo;
    float m_freeRate;
    Mode m_syncMode;
    SyncRate m_syncRate;

    juce::SmoothedValue<float> m_rateHz;
};
