
#pragma once

#include <JuceHeader.h>

// Toggle with custom GUI designed to fit in MSDial

class MSToggleLookAndFeel : public juce::LookAndFeel_V4
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    MSToggleLookAndFeel() = default;
    ~MSToggleLookAndFeel() override = default;

    // COLOURS
    void setTextColour(juce::Colour colour)
    {
        m_textColour = colour;
    }

    void setHoverColour(juce::Colour colour)
    {
        m_hoverColour = colour;
    }

    void setHighlightColour(juce::Colour colour)
    {
        m_backgroundColour = colour;
    }

    void setActiveColour(juce::Colour colour)
    {
        m_activeColour = colour;
    }

    // FONT
    void setFont(const juce::Font& font)
    {
        m_font = font;
    }

    // DRAWING
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button, bool highlighted, bool down) override
    {
        auto bounds = button.getLocalBounds().toFloat();

        // Background
        g.setColour(button.getToggleState() ? m_activeColour : m_backgroundColour);
        g.fillRoundedRectangle(bounds, 3.0f);

        // Hover overlay
        if (highlighted)
        {
            g.setColour(m_hoverColour);
            g.fillRoundedRectangle(bounds, 3.0f);
        }

        // Text
        g.setColour(m_textColour);
        g.setFont(m_font);

        g.drawFittedText(button.getButtonText(), button.getLocalBounds(),
            juce::Justification::centred, 1);
    }

private:

    // COLOURS
    juce::Colour m_textColour = juce::Colour::fromFloatRGBA(0.8f, 0.8f, 0.8f, 1.0f);
    juce::Colour m_activeColour = juce::Colours::white.withAlpha(0.2f);
    juce::Colour m_hoverColour = juce::Colours::white.withAlpha(0.15f);
    juce::Colour m_backgroundColour = juce::Colours::white.withAlpha(0.075f);

    // FONT
    juce::Font m_font { 14.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MSToggleLookAndFeel)
};

////////////////////////////////////////////////////////

class MSToggle : public juce::ToggleButton
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    MSToggle(const juce::String& onLabel, const juce::String& offLabel = {})
        : m_onLabel(onLabel),
          m_offLabel(offLabel.isEmpty() ? onLabel : offLabel)
    {
        setClickingTogglesState(true);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        updateButtonText();
        setLookAndFeel(&m_lookAndFeel);

        onClick = [this]()
        {
            updateButtonText();
        };
    }

    ~MSToggle() override
    {
        setLookAndFeel(nullptr);
    }

    // LABELS
    void setLabels(const juce::String& onLabel, const juce::String& offLabel = {})
    {
        m_onLabel = onLabel;
        m_offLabel = offLabel.isEmpty() ? onLabel : offLabel;

        updateButtonText();
    }

    // BOUNDS
    void setDialBounds(float x, float y, float width, float height)
    {
        constexpr int dialHeight = 100;
        constexpr int gap = 2;
        constexpr int labelHeight = 18;

        setBounds((int) x, (int) (y + dialHeight + gap), (int) width, labelHeight);
    }

    // COLOURS
    void setTextColour(juce::Colour colour)
    {
        m_lookAndFeel.setTextColour(colour);
        repaint();
    }

    void setHoverColour(juce::Colour colour)
    {
        m_lookAndFeel.setHoverColour(colour);
        repaint();
    }

    void setHighlightColour(juce::Colour colour)
    {
        m_lookAndFeel.setHighlightColour(colour);
        repaint();
    }

    void setActiveColour(juce::Colour colour)
    {
        m_lookAndFeel.setActiveColour(colour);
        repaint();
    }

    // FONT
    void setFont(const juce::Font& font)
    {
        m_lookAndFeel.setFont(font);
        repaint();
    }

private:

    // PRIVATE METHODS
    void updateButtonText()
    {
        setButtonText(getToggleState() ? m_onLabel : m_offLabel);
    }

    // PRIVATE MEMBERS
    juce::String m_onLabel;
    juce::String m_offLabel;

    MSToggleLookAndFeel m_lookAndFeel;
};
