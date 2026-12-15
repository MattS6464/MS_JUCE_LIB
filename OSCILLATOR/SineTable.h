#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <vector>
#include <algorithm>

class SineTable
{
public:

    // CONSTANTS
    static constexpr double PI = 3.14159265358979323846;
    static constexpr int DEFAULT_TABLE_SIZE = 2048;

    // CONSTRUCTOR & DESTRUCTOR
    SineTable() :
        m_tableSize(DEFAULT_TABLE_SIZE)
    {
    }
    
    ~SineTable() = default;

    // INIT
    void init(int tableSize = DEFAULT_TABLE_SIZE)
    {
        m_tableSize = std::max(4, tableSize);
        m_table.resize(m_tableSize);

        // fill the table with a sine wave
        for (int i = 0; i < m_tableSize; ++i)
        {
            const double phase = static_cast<double>(i) / m_tableSize;
            m_table[i] = std::sin(2.0 * PI * phase);
        }
    }

    // GETTERS
    float getValue(float phase) const
    {
        // wrap phase 0 - 1
        phase -= std::floor(phase);

        // Convert to fractional table position.
        const double position = phase * m_tableSize;

        const int index1 = static_cast<int>(position);
        const float t = static_cast<float>(position - static_cast<double>(index1));

        // Four adjacent samples, with periodic wrapping.
        const float y0 = getSample(index1 - 1);
        const float y1 = getSample(index1);
        const float y2 = getSample(index1 + 1);
        const float y3 = getSample(index1 + 2);

        // Catmull-Rom cubic interpolation.
        const float a = -0.5f * y0 + 1.5f * y1 - 1.5f * y2 + 0.5f * y3;
        const float b = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
        const float c = -0.5f * y0 + 0.5f * y2;
        const float d = y1;

        return ((a * t + b) * t + c) * t + d;
    }
    
private:

    // PRIVATE HELPERS
    float getSample(int index) const
    {
        index %= m_tableSize;

        if (index < 0)
            index += m_tableSize;

        return m_table[static_cast<size_t>(index)];
    }

    // PRIVATE MEMBERS
    int m_tableSize;
    std::vector<float> m_table;

};