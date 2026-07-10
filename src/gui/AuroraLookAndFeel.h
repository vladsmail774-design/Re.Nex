/*
  ==============================================================================
   AuroraLookAndFeel.h
   AuroraSynth Professional VST3 - Custom Look & Feel
   ==============================================================================
   
   Автор: AuroraDev Team
   Описание: 
     Реализует уникальный визуальный стиль AuroraSynth:
     - Темная тема (Deep Space) с неоновыми акцентами (Cyan/Purple).
     - Кастомная отрисовка всех стандартных компонентов JUCE.
     - Поддержка High-DPI и масштабирования.
     - Оптимизированные градиенты и тени.
     
   Лицензия: Proprietary Commercial License
  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "../core/AuroraConstants.h"

namespace aurora::gui
{

// Цветовая палитра
struct AuroraColors
{
    static constexpr float kBackgroundDark = 0.08f;
    static constexpr float kPanelDark = 0.12f;
    static constexpr float kComponentDark = 0.16f;
    
    // Основные цвета
    static const juce::Colour background;       // #1A1A1D
    static const juce::Colour panel;            // #252529
    static const juce::Colour component;        // #313138
    static const juce::Colour textPrimary;      // #E0E0E0
    static const juce::Colour textSecondary;    // #A0A0A0
    static const juce::Colour accentCyan;       // #00F0FF (Neon Cyan)
    static const juce::Colour accentPurple;     // #BD00FF (Neon Purple)
    static const juce::Colour accentGreen;      // #00FF9D (Success/Active)
    static const juce::Colour accentRed;        // #FF0055 (Error/Clip)
    static const juce::Colour knobTrack;        // #404045
};

inline const juce::Colour AuroraColors::background      { 0xFF1A1A1D };
inline const juce::Colour AuroraColors::panel           { 0xFF252529 };
inline const juce::Colour AuroraColors::component       { 0xFF313138 };
inline const juce::Colour AuroraColors::textPrimary     { 0xFFE0E0E0 };
inline const juce::Colour AuroraColors::textSecondary   { 0xFFA0A0A0 };
inline const juce::Colour AuroraColors::accentCyan      { 0xFF00F0FF };
inline const juce::Colour AuroraColors::accentPurple    { 0xFFBD00FF };
inline const juce::Colour AuroraColors::accentGreen     { 0xFF00FF9D };
inline const juce::Colour AuroraColors::accentRed       { 0xFFFF0055 };
inline const juce::Colour AuroraColors::knobTrack       { 0xFF404045 };

/**
 * @brief Основной класс стиля приложения.
 * 
 * Наследуется от juce::LookAndFeel_V4 для использования современных возможностей отрисовки.
 * Переопределяет методы draw для создания уникального вида.
 */
class AuroraLookAndFeel : public juce::LookAndFeel_V4
{
public:
    AuroraLookAndFeel()
    {
        // Установка основных цветов системы
        setColour(juce::ResizableWindow::backgroundColourId, AuroraColors::background);
        setColour(juce::Label::textColourId, AuroraColors::textPrimary);
        setColour(juce::TextButton::buttonColourId, AuroraColors::component);
        setColour(juce::TextButton::buttonOnColourId, AuroraColors::accentCyan);
        setColour(juce::TextButton::textColourOnId, AuroraColors::background);
        
        // Загрузка шрифтов (предполагается наличие ресурсов или использование системных)
        // В продакшене здесь будет загрузка .ttf из бинарных ресурсов
        auto typeface = juce::Typeface::createSystemTypefaceFor(
            juce::Font(juce::Font::sansSerif));
        setDefaultSansSerifTypeface(typeface);
        
        setupSliders();
        setupComboBoxes();
    }

    ~AuroraLookAndFeel() override = default;

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPosProportional, float rotaryStartAngle,
                          float rotaryEndAngle, juce::Slider& slider) override
    {
        const float diameter = juce::jmin(width, height);
        const float radius = diameter * 0.5f;
        const float centreX = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
        const float centreY = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        
        // Учет HiDPI
        const float pixelFactor = getRenderScaleFactor();
        const float adjustedRadius = radius * pixelFactor;

        // 1. Отрисовка фона (трек)
        {
            juce::Path backgroundArc;
            backgroundArc.addCentredArc(centreX, centreY, adjustedRadius, adjustedRadius, 
                                        0.0f, rotaryStartAngle, rotaryEndAngle, true);
            
            g.setColour(AuroraColors::knobTrack);
            g.strokePath(backgroundArc, juce::PathStrokeType(4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 2. Отрисовка активного значения (градиент)
        {
            juce::Path valueArc;
            valueArc.addCentredArc(centreX, centreY, adjustedRadius, adjustedRadius, 
                                   0.0f, rotaryStartAngle, 
                                   rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * sliderPosProportional, 
                                   true);
            
            // Градиент от Cyan к Purple
            juce::ColourGradient gradient(AuroraColors::accentCyan, 
                                          centreX - adjustedRadius, centreY - adjustedRadius,
                                          AuroraColors::accentPurple,
                                          centreX + adjustedRadius, centreY + adjustedRadius, false);
            
            g.setGradientFill(gradient);
            g.strokePath(valueArc, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            
            // Свечение (Glow effect)
            g.setColour(AuroraColors::accentCyan.withAlpha(0.3f));
            g.strokePath(valueArc, juce::PathStrokeType(9.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // 3. Отрисовка центральной точки (декор)
        {
            g.setColour(AuroraColors::component);
            g.fillEllipse(centreX - 6, centreY - 6, 12, 12);
            
            g.setColour(AuroraColors::textPrimary);
            g.fillEllipse(centreX - 2, centreY - 2, 4, 4);
        }
        
        // 4. Индикатор текущей позиции (стрелка/точка на конце дуги)
        const float angle = rotaryStartAngle + (rotaryEndAngle - rotaryStartAngle) * sliderPosProportional;
        const float indicatorRadius = adjustedRadius - 2.0f;
        const float indicatorX = centreX + std::sin(angle) * indicatorRadius;
        const float indicatorY = centreY - std::cos(angle) * indicatorRadius;
        
        g.setColour(AuroraColors::textPrimary);
        g.fillEllipse(indicatorX - 2.5f, indicatorY - 2.5f, 5.0f, 5.0f);
    }

    void drawTextBox(juce::Graphics& g, juce::Rectangle<int> area, bool isEditable,
                     const juce::String& text) override
    {
        if (text.isEmpty()) return;

        g.setColour(AuroraColors::textPrimary);
        g.setFont(14.0f);
        g.drawFittedText(text, area.reduced(4, 0), juce::Justification::centred, 1);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.5f);
        auto cornerSize = 4.0f;

        // Основной фон
        juce::Colour baseColour = backgroundColour;
        if (shouldDrawButtonAsDown)
            baseColour = baseColour.darker(0.2f);
        else if (shouldDrawButtonAsHighlighted)
            baseColour = baseColour.brighter(0.1f);

        g.setColour(baseColour);
        g.fillRoundedRectangle(bounds, cornerSize);

        // Рамка при наведении или нажатии
        if (shouldDrawButtonAsHighlighted || shouldDrawButtonAsDown)
        {
            g.setColour(AuroraColors::accentCyan.withAlpha(0.5f));
            g.drawRoundedRectangle(bounds, cornerSize, 1.5f);
        }
        else
        {
            g.setColour(AuroraColors::component.brighter(0.1f));
            g.drawRoundedRectangle(bounds, cornerSize, 1.0f);
        }
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted,
                          bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(2);
        float width = bounds.getWidth();
        float height = bounds.getHeight();
        float diameter = juce::jmin(width, height) * 0.6f;
        
        bool isOn = button.getToggleState();
        
        // Фон переключателя
        g.setColour(isOn ? AuroraColors::accentPurple : AuroraColors::knobTrack);
        g.fillRoundedRectangle(bounds, height * 0.5f);
        
        // Круглая ручка
        float circleX = isOn ? (bounds.getRight() - diameter - 2) : (bounds.getX() + 2);
        g.setColour(AuroraColors::textPrimary);
        g.setDropShadowEffect(juce::DropShadow(AuroraColors::background, 4, {0, 2}));
        g.fillEllipse(circleX, bounds.getY() + (height - diameter) * 0.5f, diameter, diameter);
        
        // Свечение если включено
        if (isOn)
        {
            g.setColour(AuroraColors::accentPurple.withAlpha(0.4f));
            g.fillEllipse(circleX - 2, bounds.getY() + (height - diameter) * 0.5f - 2, diameter + 4, diameter + 4);
        }
    }
    
    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override
    {
        auto bounds = box.getLocalBounds().toFloat().reduced(1);
        g.setColour(AuroraColors::component);
        g.fillRoundedRectangle(bounds, 4.0f);
        
        g.setColour(isButtonDown ? AuroraColors::accentCyan : AuroraColors::textSecondary);
        g.drawRoundedRectangle(bounds, 4.0f, 1.5f);
        
        // Стрелочка
        juce::Path arrow;
        float cx = static_cast<float>(buttonX + buttonW / 2);
        float cy = static_cast<float>(buttonY + buttonH / 2);
        arrow.startNewSubPath(cx - 4, cy - 2);
        arrow.lineTo(cx + 4, cy - 2);
        arrow.lineTo(cx, cy + 2);
        arrow.closeSubPath();
        
        g.setColour(AuroraColors::textPrimary);
        g.fillPath(arrow);
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& labelToPosition) override
    {
        labelToPosition.setBounds(1, 1, box.getWidth() - 20, box.getHeight() - 2);
        labelToPosition.setJustificationType(juce::Justification::centredLeft);
    }
    
    // Улучшенный скроллбар
    void drawScrollbar(juce::Graphics& g, juce::ScrollBar& scrollbar,
                       int x, int y, int width, int height,
                       bool isScrollbarVertical, int thumbStartPosition,
                       int thumbSize, bool isMouseOver, bool isMouseDown) override
    {
        juce::Rectangle<int> thumbArea(x, y, width, height);
        if (isScrollbarVertical)
            thumbArea.setHeight(thumbSize);
        else
            thumbArea.setWidth(thumbSize);

        // Фон
        g.setColour(AuroraColors::background);
        g.fillRect(x, y, width, height);

        // Палец
        juce::Colour thumbColour = isMouseDown ? AuroraColors::accentCyan : 
                                   (isMouseOver ? AuroraColors::accentCyan.withAlpha(0.7f) : 
                                    AuroraColors::component.brighter(0.2f));
        
        g.setColour(thumbColour);
        
        if (isScrollbarVertical)
            g.fillRoundedRectangle(thumbArea.toFloat().reduced(2, 0), 3.0f);
        else
            g.fillRoundedRectangle(thumbArea.toFloat().reduced(0, 2), 3.0f);
    }

private:
    void setupSliders()
    {
        setColour(juce::Slider::rotarySliderFillColourId, AuroraColors::accentCyan);
        setColour(juce::Slider::rotarySliderOutlineColourId, AuroraColors::knobTrack);
        setColour(juce::Slider::thumbColourId, AuroraColors::textPrimary);
        setColour(juce::Slider::trackColourId, AuroraColors::knobTrack);
    }
    
    void setupComboBoxes()
    {
        setColour(juce::ComboBox::backgroundColourId, AuroraColors::component);
        setColour(juce::ComboBox::textColourId, AuroraColors::textPrimary);
        setColour(juce::ComboBox::outlineColourId, AuroraColors::accentCyan);
    }
};

} // namespace aurora::gui
