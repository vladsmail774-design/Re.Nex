/*
  ==============================================================================
   AuroraKnob.h
   AuroraSynth Professional VST3 - Custom Rotary Knob Component
   ==============================================================================
   
   Автор: AuroraDev Team
   Описание:
     Высокопроизводительный компонент регулятора (крутилки) с поддержкой:
     - Drag-to-value (перетаскивание вверх/вниз для изменения значения).
     - Double-click для сброса к значению по умолчанию.
     - Точный режим (Shift+drag) для тонкой настройки.
     - Отображение значения в реальном времени.
     - Полная поддержка HiDPI.
     
   Лицензия: Proprietary Commercial License
  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "AuroraLookAndFeel.h"

namespace aurora::gui
{

/**
 * @brief Продвинутый компонент rotary knob для управления параметрами.
 * 
 * Реализует эргономику профессиональных DAW: клик и тянуть для изменения,
 * двойной клик для сброса, Shift для точного режима.
 */
class AuroraKnob : public juce::Component,
                   private juce::Timer,
                   public juce::SettableTooltipClient
{
public:
    /** Конструктор.
     * @param name Имя параметра (отображается как tooltip и label).
     * @param minValue Минимальное значение.
     * @param maxValue Максимальное значение.
     * @param defaultValue Значение по умолчанию (для сброса).
     * @param suffix Суффикс для отображения (например, "Hz", "dB", "%").
     */
    AuroraKnob(const juce::String& name,
               float minValue = 0.0f,
               float maxValue = 1.0f,
               float defaultValue = 0.5f,
               const juce::String& suffix = {})
        : name_(name),
          minValue_(minValue),
          maxValue_(maxValue),
          defaultValue_(defaultValue),
          currentValue_(defaultValue),
          suffix_(suffix),
          isFineMode_(false),
          dragStartY_(0),
          dragStartValue_(0)
    {
        setTooltip(name);
        setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
        
        // Создаем внутренний слайдер для обработки логики
        addAndMakeVisible(&slider_);
        slider_.setRange(minValue, maxValue);
        slider_.setValue(defaultValue, juce::dontSendNotification);
        slider_.setTextBoxStyle(juce::Slider::NoTextBox, true, 0, 0);
        slider_.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f,
                                    juce::MathConstants<float>::pi * 2.75f,
                                    true);
        
        slider_.onValueChange = [this]() {
            currentValue_ = static_cast<float>(slider_.getValue());
            if (onValueChanged)
                onValueChanged(currentValue_);
            repaint();
        };
        
        startTimer(60); // Для обновления UI при внешнем изменении
    }
    
    ~AuroraKnob() override = default;
    
    /** Установить текущее значение. */
    void setValue(float newValue, juce::NotificationType notification = juce::sendNotification)
    {
        const float clamped = juce::jlimit(minValue_, maxValue_, newValue);
        slider_.setValue(clamped, notification);
    }
    
    /** Получить текущее значение. */
    float getValue() const noexcept { return currentValue_; }
    
    /** Установить значение по умолчанию. */
    void setDefaultValue(float value) { defaultValue_ = value; }
    
    /** Получить значение по умолчанию. */
    float getDefaultValue() const noexcept { return defaultValue_; }
    
    /** Сбросить к значению по умолчанию. */
    void resetToDefault()
    {
        setValue(defaultValue_);
    }
    
    /** Callback при изменении значения. */
    std::function<void(float)> onValueChanged;
    
    /** Установить суффикс отображения. */
    void setSuffix(const juce::String& suffix)
    {
        suffix_ = suffix;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        // Фон не рисуем, прозрачный
        g.fillAll(juce::Colours::transparentBlack);
        
        // Рисуем label снизу
        if (!name_.isEmpty())
        {
            g.setColour(AuroraColors::textSecondary);
            g.setFont(12.0f);
            g.drawFittedText(name_, getLocalBounds().removeFromBottom(16),
                             juce::Justification::centredTop, 1);
        }
        
        // Рисуем значение над ручкой
        g.setColour(AuroraColors::textPrimary);
        g.setFont(13.0f);
        const auto valueBounds = getLocalBounds().removeFromTop(20);
        g.drawFittedText(formatValue(currentValue_), valueBounds,
                         juce::Justification::centredBottom, 1);
    }
    
    void resized() override
    {
        // Слайдер занимает всю область кроме места под текст
        auto area = getLocalBounds();
        area.removeFromBottom(16); // место под label
        area.removeFromTop(20);    // место под значение
        
        // Центрируем квадратную область для knob
        const int size = juce::jmin(area.getWidth(), area.getHeight());
        slider_.setBounds(area.removeFromTop(size).reduced(4));
    }
    
    void mouseDown(const juce::MouseEvent& event) override
    {
        if (event.mods.isPopupMenu())
        {
            // Правый клик - контекстное меню (можно добавить)
            return;
        }
        
        dragStartY_ = event.getScreenY();
        dragStartValue_ = currentValue_;
        isFineMode_ = event.mods.isShiftDown();
        
        // Захватываем мышь
        startDragging();
    }
    
    void mouseDrag(const juce::MouseEvent& event) override
    {
        if (!isMouseButtonDown())
            return;
            
        const int deltaY = dragStartY_ - event.getScreenY();
        const float range = maxValue_ - minValue_;
        
        // Коэффициент чувствительности
        float sensitivity = isFineMode_ ? 0.002f : 0.01f;
        const float deltaValue = static_cast<float>(deltaY) * range * sensitivity;
        
        const float newValue = juce::jlimit(minValue_, maxValue_, dragStartValue_ + deltaValue);
        setValue(newValue);
    }
    
    void mouseUp(const juce::MouseEvent& event) override
    {
        stopDragging();
    }
    
    void mouseDoubleClick(const juce::MouseEvent& event) override
    {
        resetToDefault();
    }
    
private:
    void startDragging()
    {
        setMouseCursor(juce::MouseCursor::NoCursor);
        juce::Desktop::getInstance().getMainMouseSource().enableUnboundedMouseMovement(true);
    }
    
    void stopDragging()
    {
        setMouseCursor(juce::MouseCursor::LeftRightResizeCursor);
        juce::Desktop::getInstance().getMainMouseSource().enableUnboundedMouseMovement(false);
    }
    
    juce::String formatValue(float value) const
    {
        juce::String text;
        
        // Форматирование в зависимости от диапазона
        if (range_ > 1000.0f)
            text = juce::String(value, 1);
        else if (range_ > 100.0f)
            text = juce::String(value, 1);
        else if (range_ > 1.0f)
            text = juce::String(value, 2);
        else
            text = juce::String(value, 3);
            
        if (!suffix_.isEmpty())
            text += " " + suffix_;
            
        return text;
    }
    
    void timerCallback() override
    {
        // Синхронизация с внешними изменениями (например, автоматизация)
        const float externalValue = static_cast<float>(slider_.getValue());
        if (std::abs(externalValue - currentValue_) > 0.0001f)
        {
            currentValue_ = externalValue;
            repaint();
        }
    }
    
    // Данные
    juce::String name_;
    float minValue_;
    float maxValue_;
    float defaultValue_;
    float currentValue_;
    float range_{maxValue_ - minValue_};
    juce::String suffix_;
    
    bool isFineMode_;
    int dragStartY_;
    float dragStartValue_;
    
    // Внутренний слайдер для обработки стандартной логики JUCE
    juce::Slider slider_;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AuroraKnob)
};

} // namespace aurora::gui
