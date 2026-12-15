
#pragma once

#include <JuceHeader.h>

// ComboBox with custom GUI designed to fit in MSDial

class MSComboBoxLookAndFeel : public juce::LookAndFeel_V4
{
public:

    // CONSTRUCTOR & DESTRUCTOR
    MSComboBoxLookAndFeel() = default;
    ~MSComboBoxLookAndFeel() override = default;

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

    // FONT
    void setFont(const juce::Font& font)
    {
        m_font = font;
    }

    // DRAWING
    void drawComboBox(juce::Graphics& g, int width, int height,
                      bool buttonDown, int buttonX, int buttonY,
                      int buttonW, int buttonH, juce::ComboBox& box) override
    {
        auto bounds = juce::Rectangle<float>(0.0f, 0.0f, (float) width, (float) height);

        // Background
        g.setColour(m_backgroundColour);
        g.fillRoundedRectangle(bounds, 3.0f);

        // Hover highlight
        if (box.isMouseOverOrDragging())
        {
            g.setColour(m_hoverColour);
            g.fillRoundedRectangle(bounds, 3.0f);
        }

        // Custom text
        g.setColour(m_textColour);
        g.setFont(m_font);

        g.drawFittedText(box.getText(), box.getLocalBounds(),
            juce::Justification::centred, 1);
    }

    juce::Label* createComboBoxTextBox(juce::ComboBox&) override
    {
        class HiddenComboBoxLabel : public juce::Label
        {
        public:
            void paint(juce::Graphics&) override {}
        };

        return new HiddenComboBoxLabel();
    }

private:

    // COLOURS
    juce::Colour m_textColour = juce::Colour::fromFloatRGBA(0.8f, 0.8f, 0.8f, 1.0f);
    juce::Colour m_hoverColour = juce::Colours::white.withAlpha(0.15f);
    juce::Colour m_backgroundColour = juce::Colours::white.withAlpha(0.075f);

    // FONT
    juce::Font m_font { 14.0f };
};

////////////////////////////////////////////////////////

class MSComboBox : public juce::ComboBox
{
public:

    // CONSTRUCTOR & DESTRUCTOR

    MSComboBox()
    {
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        setJustificationType(juce::Justification::centred);

        setLookAndFeel(&m_lookAndFeel);
    }

    ~MSComboBox() override
    {
        setLookAndFeel(nullptr);
    }

    // BOUNDS
    void setDialBounds(float x, float y, float width,float height)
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

private:

    // LOOK AND FEEL
    MSComboBoxLookAndFeel m_lookAndFeel;
};
