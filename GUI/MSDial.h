#pragma once

#include <JuceHeader.h>
#include <cmath>
#include <type_traits>
#include <algorithm>

#include <vector>

// dial with custom control over mouse events and a custom GUI.

template <typename T>
class MSDialInterface : public juce::Slider
{
    static_assert(std::is_arithmetic_v<T>, "DialSlider ValueType must be an arithmetic type.");

public:

    // CONSTRUCTOR & DESTRUCTOR
    MSDialInterface() : 
        m_lastMousePosition(0, 0),
        m_dragValue(0.0),
        m_dragRemainder(0.0),
        m_dragProportion(0.0),
        m_dragSensitivity(0.8)
    {
        setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    }
    
    ~MSDialInterface() override = default;

    // MOUSE EVENTS
    void mouseDown(const juce::MouseEvent& event) override
    {
        m_lastMousePosition = event.source.getScreenPosition();
        m_dragValue = getValue();
        m_dragProportion = valueToProportionOfLength(m_dragValue);
        m_dragRemainder = 0.0;
    }

    void mouseDrag(const juce::MouseEvent& event) override
    {
        const auto currentMousePosition = event.source.getScreenPosition();
        const bool shiftActive = event.mods.isShiftDown();

        const double distance = static_cast<double>(m_lastMousePosition.y - currentMousePosition.y);
        const double sensitivity = shiftActive ? m_dragSensitivity * 0.1 : m_dragSensitivity;

        // float or double behaviour
        if constexpr (!std::is_integral_v<T>)
        {
            const double proportionChange = (distance / 100.0) * sensitivity;
            m_dragProportion += proportionChange;
            m_dragProportion = std::clamp(m_dragProportion, 0.0, 1.0);

            const double newValue = proportionOfLengthToValue(m_dragProportion);
            setValue(newValue, juce::sendNotificationSync);
        }
        else
        {
            const double range = getMaximum() - getMinimum();
            const double valueChange = (distance / 100.0) * range * sensitivity;

            m_dragRemainder += valueChange;
            
            const double integerChange = std::trunc(m_dragRemainder);

            if (integerChange != 0.0)
            {
                m_dragValue = std::clamp(m_dragValue + integerChange, getMinimum(), getMaximum());

                setValue(std::round(m_dragValue), juce::sendNotificationSync);

                if (m_dragValue == getMinimum() || m_dragValue == getMaximum())
                    m_dragRemainder = 0.0;
                else
                    m_dragRemainder -= integerChange;
            }
        }

        m_lastMousePosition = currentMousePosition;
    }

private:

    // MEMBER VARIABLES
    juce::Point<float> m_lastMousePosition;
    double m_dragValue;
    double m_dragRemainder;
    double m_dragProportion;
    double m_dragSensitivity;
};

////////////////////////////////////////////////////////

class MSDialLookAndFeel : public juce::LookAndFeel_V4
{
public:

    // CONSTANTS    
    static constexpr double PI = 3.14159265358979323846;
    static constexpr double TWOPI = 2.0 * PI;

    // CONSTRUCTOR & DESTRUCTOR
    MSDialLookAndFeel() = default;
    ~MSDialLookAndFeel() override = default;

    // SETTERS
    void setNumDashes(std::size_t numDashes)
    {
        m_numDashes = numDashes;
    }

    void setLongDashInterval(std::size_t interval)
    {
        m_longDashInterval = std::max<std::size_t>(1, interval);
    }

    //  DRAWING
    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
        float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
            juce::Slider& slider) override
    {
        // DIMENSIONS
        const float size = juce::jmin(width, height);

        const float centreX = x + width * 0.5f;
        const float centreY = y + height * 0.5f;

        const float outerRadius = size / 3.0f;
        const float innerRadius = outerRadius * 0.98f;

        const float dashLength = outerRadius / 6.0f;
        const float dashWidth = outerRadius / 30.0f;

        const float shadowOffsetTall = dashLength;
        const float shadowOffsetSmall = outerRadius / 10.0f;

        const double rotation = (sliderPos - 0.5) * 0.75 - 0.25;
        const double angle = rotation * TWOPI;

        // DRAW
        // dashes
        drawDashes(g, centreX, centreY, outerRadius,
            dashLength, dashWidth, m_numDashes, m_needleColour);

        // outer shadow
        drawOuterDial(g, centreX + shadowOffsetSmall,
            centreY + shadowOffsetSmall, outerRadius, m_shadowColour);

        // outer dial
        drawOuterDial(g, centreX, centreY, outerRadius, m_outerDialColour);

        // outer needle
        drawNeedle(g, centreX, centreY, outerRadius * 0.85f, angle,
            outerRadius, m_outerNeedleColour);

        // inner shadow
        drawInnerDial(g, centreX + shadowOffsetTall, centreY + shadowOffsetTall, 
            innerRadius, angle, m_shadowColour);

        // inner dial base
        drawInnerDial(g, centreX, centreY, innerRadius, angle, m_midDialColour);

        // inner dial top
        drawInnerDial(g, centreX, centreY, innerRadius * 0.9f, angle, m_dialColour);

        // inner needle
        drawNeedle(g, centreX, centreY, innerRadius * 0.72f, angle, 
            outerRadius, m_needleColour);
    }

private:

    // DRAWING HELPERS
    void drawOuterDial(juce::Graphics& g, float centreX, float centreY,
        float radius, juce::Colour colour)
    {
        juce::ColourGradient gradient(colour.brighter(0.2f), 
            centreX - radius, centreY - radius,
            colour.darker(0.4f),
            centreX + radius, centreY + radius,
            false);

        gradient.addColour(0.5f, colour);

        g.setGradientFill(gradient);
        g.fillEllipse(centreX - radius, centreY - radius,
            radius * 2.0f, radius * 2.0f);
    }

    void drawInnerDial(juce::Graphics& g, float centreX, float centreY,
        float radius, double angle, juce::Colour colour)
    {
        juce::Path path;

        const size_t dialSides = 7;
        constexpr size_t pointCount = dialSides * 2;
        const float innerPointRadius = radius * 0.87f;

        // find first point
        const float x = centreX + std::cos(angle) * radius;
        const float y = centreY + std::sin(angle) * radius;

        path.startNewSubPath(x, y);

        // add points
        for (size_t i = 1; i < pointCount; ++i)
        {
            const double pointAngle = (static_cast<double>(i) / static_cast<double>(pointCount)
                    + angle / TWOPI) * TWOPI;

            const float pointRadius = (i % 2 == 0) ? radius : innerPointRadius;

            const float x = centreX + std::cos(pointAngle) * pointRadius;
            const float y = centreY + std::sin(pointAngle) * pointRadius;

            path.lineTo(x, y);
        }

        path.closeSubPath();

        // border
        g.setColour(juce::Colours::black.withAlpha(0.1f));
        g.strokePath(path, juce::PathStrokeType(3.0f, 
            juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // fill
        juce::ColourGradient gradient(colour.brighter(0.2f),
            centreX - radius, centreY - radius,
            colour.darker(0.7f),
            centreX + radius, centreY + radius,
            false);

        gradient.addColour(0.5f, colour);

        g.setGradientFill(gradient);
        g.fillPath(path);
    }

    void drawNeedle(juce::Graphics& g, float centreX, float centreY,
        float needleLength, double angle, float outerRadius, juce::Colour colour)
    {
        const float needleWidth = outerRadius / 3.5f;
        const float centreOffset =outerRadius / 4.0f;
        const float cosAngle = static_cast<float>(std::cos(angle));
        const float sinAngle = static_cast<float>(std::sin(angle));
        const float initialX = centreX + cosAngle * centreOffset;
        const float initialY = centreY + sinAngle * centreOffset;
        const float endX = centreX + cosAngle * (centreOffset + needleLength);
        const float endY = centreY + sinAngle * (centreOffset + needleLength);
        const float xWidth = -sinAngle * (needleWidth / 2.0f);
        const float yWidth = cosAngle * (needleWidth / 2.0f);

        // path
        juce::Path path;

        path.startNewSubPath(initialX + xWidth, initialY + yWidth);
        path.lineTo(endX + xWidth, endY + yWidth);
        path.lineTo(endX - xWidth, endY - yWidth);
        path.lineTo(initialX - xWidth, initialY - yWidth);
        path.closeSubPath();

        // fill needle
        juce::ColourGradient gradient(colour,
            centreX - outerRadius, centreY - outerRadius,
            colour.darker(0.25f),
            centreX + outerRadius, centreY + outerRadius,
            false);

        g.setGradientFill(gradient);
        g.fillPath(path);


        // fill circle at the base of the needle
        const float circleX = centreX + cosAngle * centreOffset * 1.2f;
        const float circleY = centreY + sinAngle * centreOffset * 1.2f;

        g.fillEllipse(circleX - needleWidth / 2.0f, circleY - needleWidth / 2.0f,
            needleWidth,needleWidth);
    }

    void drawDashes(juce::Graphics& g, float centreX, float centreY,
        float outerRadius, float dashLength, float dashWidth,
        size_t numDashes, juce::Colour colour)
    {
        g.setColour(colour);

        const float offset = outerRadius * 1.05f;

        if (numDashes < 2)
            return;

        for (size_t i = 0; i < numDashes; ++i)
        {
            const float normalised = static_cast<float>(i) / static_cast<float>(numDashes - 1);

            const double rotation = (normalised - 0.5) * 0.75 - 0.25;
            const double angle = rotation * TWOPI;

            // dash length
            const bool isFirstDash = (i == 0);
            const bool isLastDash = (i == numDashes - 1);
            const bool isLongDash = isFirstDash || isLastDash || (i % m_longDashInterval == 0);

            // DASH SIZE
            const float length = isLongDash ? dashLength * 1.75f : dashLength;
            const float width = isLongDash ? dashWidth * 1.75f : dashWidth;

            // dash position
            const float cosAngle = static_cast<float>(std::cos(angle));
            const float sinAngle = static_cast<float>(std::sin(angle));
            const float initialX = centreX + cosAngle * offset;
            const float initialY = centreY + sinAngle * offset;
            const float endX = centreX + cosAngle * (offset + length);
            const float endY = centreY + sinAngle * (offset + length);
            const float xWidth = -sinAngle * width * 0.5f;
            const float yWidth = cosAngle * width * 0.5f;

            // path
            juce::Path path;

            path.startNewSubPath(initialX + xWidth, initialY + yWidth);
            path.lineTo(endX + xWidth, endY + yWidth);
            path.lineTo(endX - xWidth, endY - yWidth);
            path.lineTo(initialX - xWidth, initialY - yWidth);
            path.closeSubPath();

            g.fillPath(path);
        }
    }

    // MEMBER VARIABLES
    std::size_t m_numDashes = 25;
    std::size_t m_longDashInterval = 4;

    // colours
    const juce::Colour m_dialColour = juce::Colour::fromFloatRGBA(0.313725f, 0.313725f, 0.313725f,1.0f);
    const juce::Colour m_midDialColour = m_dialColour.withMultipliedBrightness(0.9f);
    const juce::Colour m_outerDialColour = m_dialColour.withMultipliedBrightness(0.75f);
    const juce::Colour m_shadowColour = juce::Colours::black.withAlpha(0.4f);
    const juce::Colour m_needleColour = juce::Colour::fromFloatRGBA(0.8f, 0.8f, 0.8f, 1.0f);
    const juce::Colour m_outerNeedleColour = m_needleColour.withMultipliedBrightness(0.75f);
};

////////////////////////////////////////////////////////

template <typename T>
class MSDial : public juce::Component
{
    static_assert(std::is_arithmetic_v<T>, "ValueType must be an arithmetic type.");

public:

    // CONSTRUCTOR & DESTRUCTOR
    MSDial(const juce::String& name, bool showName = true)
        : m_name(name)
    {
        // SLIDER
        m_slider.setRange(0.0, 1.0, std::is_integral_v<T> ? 1.0 : 0.0);
        m_slider.setValue(0.0, juce::dontSendNotification);
        m_slider.setLookAndFeel(&m_lookAndFeel);

        m_slider.onValueChange = [this]
        {
            updateValueText();
            repaint();
        };

        addAndMakeVisible(m_slider);

        // NAME LABEL
        m_nameLabel.setInterceptsMouseClicks(false, false);

        if (showName)
        {
            m_nameLabel.setText(m_name, juce::dontSendNotification);
            m_nameLabel.setJustificationType(juce::Justification::centred);
            m_nameLabel.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
            m_nameLabel.setColour(juce::Label::textColourId,juce::Colour::fromFloatRGBA(0.8f, 0.8f, 0.8f, 1.0f));

            addAndMakeVisible(m_nameLabel);
        }

        // VALUE EDITOR
        m_valueEditor.setJustificationType(juce::Justification::centred);
        m_valueEditor.setColour(juce::Label::backgroundColourId, juce::Colours::transparentBlack);
        m_valueEditor.setColour(juce::Label::outlineColourId, juce::Colours::transparentBlack);
        m_valueEditor.setColour(juce::Label::textColourId, juce::Colour::fromFloatRGBA(0.8f, 0.8f, 0.8f, 1.0f));
        m_valueEditor.setEditable(true, true, false);
        m_valueEditor.onEditorHide = [this]
        {
            commitValueText();
        };

        addAndMakeVisible(m_valueEditor);

        updateNumDashes();
        updateValueText();
    }

    ~MSDial() override
    {
        m_slider.setLookAndFeel(nullptr);
    }

    // SLIDER ACCESS
    MSDialInterface<T>& getSlider()
    {
        return m_slider;
    }

    const MSDialInterface<T>& getSlider() const
    {
        return m_slider;
    }

    // CONFIGURATION
    void setRange(T minimum, T maximum, T interval = T{})
    {
        m_slider.setRange(static_cast<double>(minimum), static_cast<double>(maximum), 
                static_cast<double>(interval));

        updateValueText();
        updateNumDashes();
        repaint();
    }

    void setSuffix(const juce::String& suffix)
    {
        m_suffix = suffix;
        updateValueText();
    }

    void setValueOptions(std::vector<juce::String> options)
    {
        jassert(!options.empty());

        if (options.empty())
            return;

        m_valueOptions = std::move(options);

        // Configure the slider to use integer indices.
        m_slider.setRange(0.0, static_cast<double>(m_valueOptions.size() - 1), 1.0);

        updateValueText();
        updateNumDashes();
        repaint();
    }

    void setMaximumIntDashes(std::size_t maxDashes)
    {
        m_maxIntegerDashes = std::max<std::size_t>(2, maxDashes);
        updateNumDashes();
    }

    // LAYOUT
    void resized() override
    {
        auto bounds = getLocalBounds();

        constexpr int dialHeight = 100;
        constexpr int labelHeight = 18;

        // SLIDER
        auto dialBounds = bounds.removeFromTop(dialHeight);
        m_slider.setBounds(dialBounds);

        // NAME LABEL
        bounds.removeFromTop(2);
        m_nameLabel.setBounds(bounds.removeFromTop(labelHeight));

        // VALUE EDITOR
        m_valueEditor.setBounds(bounds.removeFromTop(labelHeight));
    }

private:

    // UPDATE NUMBER OF DASHES
    void updateNumDashes()
    {
        if (!m_valueOptions.empty() || std::is_integral_v<T>)
        {
            const double range = m_slider.getMaximum() - m_slider.getMinimum();
            const double interval = m_slider.getInterval() > 0.0
                ? m_slider.getInterval() : 1.0;

            const auto numValues = static_cast<std::size_t>(
                std::floor(range / interval + 0.5) + 1.0);

            const auto numDashes = std::max<std::size_t>(
                2, std::min(numValues, m_maxIntegerDashes));

            m_lookAndFeel.setNumDashes(numDashes);

            const auto longDashInterval = std::max<std::size_t>(
                1, (numDashes - 1) / 4);

            m_lookAndFeel.setLongDashInterval(longDashInterval);
        }
        else
        {
            m_lookAndFeel.setNumDashes(25);
            m_lookAndFeel.setLongDashInterval(4);
        }

        m_slider.repaint();
    }

    juce::String formatValue(double value) const
    {
        const double absValue = std::abs(value);

        if (absValue >= 100.0)
            return juce::String(static_cast<juce::int64>(std::round(value)));

        if (absValue >= 10.0)
            return juce::String(value, 1);

        return juce::String(value, 2);
    }

    // VALUE DISPLAY
    void updateValueText()
    {
        if (m_valueEditor.isBeingEdited())
            return;

        juce::String text;

        if (!m_valueOptions.empty())
        {
            const int index = juce::jlimit(0,
                static_cast<int>(m_valueOptions.size()) - 1,
                static_cast<int>(std::round(m_slider.getValue())));

            text = m_valueOptions[static_cast<std::size_t>(index)];
        }
        else if constexpr (std::is_integral_v<T>)
        {
            // Integer controls are always displayed as whole numbers.
            text = juce::String(static_cast<juce::int64>(std::round(m_slider.getValue())));
        }
        else
        {
            text = formatValue(m_slider.getValue());
        }

        m_valueEditor.setText(text + m_suffix, juce::dontSendNotification);
    }


    // COMMIT MANUAL VALUE
    void commitValueText()
    {
        juce::String text = m_valueEditor.getText().trim();

        // Remove suffix.
        if (m_suffix.isNotEmpty() && text.endsWithIgnoreCase(m_suffix))
            text = text.dropLastCharacters(m_suffix.length()).trim();

        if (text.isEmpty())
        {
            updateValueText();
            return;
        }

        // Translate option text into its corresponding index.
        if (!m_valueOptions.empty())
        {
            const auto it = std::find_if(m_valueOptions.begin(), m_valueOptions.end(),
                [&text](const juce::String& option)
                {
                    return option.trim().equalsIgnoreCase(text);
                });

            if (it != m_valueOptions.end())
            {
                const auto index = std::distance(m_valueOptions.begin(), it);

                m_slider.setValue(static_cast<double>(index), juce::sendNotificationSync);
            }

            // Invalid text restores the currently selected option.
            updateValueText();
            repaint();
            return;
        }

        // Convert numerical input.
        double value = text.getDoubleValue();

        // Clamp to parameter range.
        value = juce::jlimit(m_slider.getMinimum(), m_slider.getMaximum(), value);

        // Integer controls always resolve to an integer.
        if constexpr (std::is_integral_v<T>)
            value = std::round(value);

        m_slider.setValue(value, juce::sendNotificationSync);

        updateValueText();
        repaint();
    }

    // MEMBER VARIABLES
    MSDialLookAndFeel m_lookAndFeel;
    MSDialInterface<T> m_slider;

    juce::Label m_nameLabel;
    juce::Label m_valueEditor;

    std::vector<juce::String> m_valueOptions;

    juce::String m_name;
    juce::String m_suffix;

    std::size_t m_maxIntegerDashes = 25;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MSDial)
};
