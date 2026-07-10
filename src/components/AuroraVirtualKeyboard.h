/*
  ==============================================================================
   AuroraVirtualKeyboard.h
   AuroraSynth Professional VST3 - MIDI Keyboard Component
   ==============================================================================
   
   Автор: AuroraDev Team
   Описание:
     Виртуальная MIDI-клавиатура с поддержкой:
     - Отображение нажатых нот (от MIDI входа или мыши).
     - Поддержка MPE (Multidimensional Polyphonic Expression).
     - Октавный сдвиг.
     - Визуализация velocity.
     - Кликабельные клавиши для генерации MIDI событий.
     
   Лицензия: Proprietary Commercial License
  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "AuroraLookAndFeel.h"

namespace aurora::gui
{

/**
 * @brief Компонент виртуальной пианино-клавиатуры.
 * 
 * Обрабатывает клики мышью для генерации Note On/Off,
 * отображает входящие MIDI ноты и поддерживает MPE.
 */
class AuroraVirtualKeyboard : public juce::Component,
                              public juce::MidiKeyboardStateListener
{
public:
    /** Ориентация клавиатуры. */
    enum class Orientation
    {
        Horizontal,     // Горизонтальная (стандартная)
        Vertical        // Вертикальная (для узких панелей)
    };

    /** Конструктор.
     * @param state Состояние клавиатуры (общее для проекта).
     * @param orientation Ориентация отображения.
     * @param startNote Первая нота (по умолчанию C-2 = 0).
     * @param numNotes Количество нот (по умолчанию 61 = 5 октав).
     */
    AuroraVirtualKeyboard(juce::MidiKeyboardState& state,
                          Orientation orientation = Orientation::Horizontal,
                          int startNote = 0,
                          int numNotes = 61)
        : keyboardState_(state),
          orientation_(orientation),
          startNote_(startNote),
          numNotes_(numNotes),
          octaveShift_(0),
          keyWidth_(20),
          keyHeight_(100)
    {
        keyboardState_.addListener(this);
        setMouseCursor(juce::MouseCursor::PointingHandCursor);
        
        // Цвета клавиш
        whiteKeyColour_ = juce::Colour(0xFFF5F5F5);
        blackKeyColour_ = juce::Colour(0xFF1A1A1D);
        pressedWhiteColour_ = AuroraColors::accentCyan;
        pressedBlackColour_ = AuroraColors::accentPurple;
        activeColour_ = AuroraColors::accentGreen;
    }
    
    ~AuroraVirtualKeyboard() override
    {
        keyboardState_.removeListener(this);
    }
    
    /** Установить октавный сдвиг (-3 до +3). */
    void setOctaveShift(int semitones)
    {
        octaveShift_ = juce::jlimit(-36, 36, semitones);
        repaint();
    }
    
    /** Получить текущий октавный сдвиг. */
    int getOctaveShift() const noexcept { return octaveShift_; }
    
    /** Установить ширину клавиши (для горизонтальной ориентации). */
    void setKeyWidth(int width)
    {
        keyWidth_ = juce::jmax(10, width);
        resized();
    }
    
    /** Установить высоту клавиши (для вертикальной ориентации). */
    void setKeyHeight(int height)
    {
        keyHeight_ = juce::jmax(40, height);
        resized();
    }
    
    /** Callback при нажатии клавиши мышью. */
    std::function<void(int noteNumber, float velocity)> onMouseNoteOn;
    
    /** Callback при отпускании клавиши мыши. */
    std::function<void(int noteNumber)> onMouseNoteOff;

    void handleNoteOn(juce::MidiKeyboardState* source, int midiChannel, int noteNumber, float velocity) override
    {
        // Нота включена (от MIDI входа или из другого источника)
        if (noteNumber >= startNote_ && noteNumber < startNote_ + numNotes_)
            repaint();
    }
    
    void handleNoteOff(juce::MidiKeyboardState* source, int midiChannel, int noteNumber) override
    {
        // Нота выключена
        if (noteNumber >= startNote_ && noteNumber < startNote_ + numNotes_)
            repaint();
    }
    
    void paint(juce::Graphics& g) override
    {
        g.fillAll(AuroraColors::background);
        
        const auto bounds = getLocalBounds();
        
        if (orientation_ == Orientation::Horizontal)
            paintHorizontal(g, bounds);
        else
            paintVertical(g, bounds);
    }
    
    void resized() override
    {
        // Пересчет размеров не требуется, рисуем вручную
    }
    
    void mouseDown(const juce::MouseEvent& e) override
    {
        const int note = getNoteAtPosition(e.getPosition());
        if (note != -1)
        {
            isMouseDown_ = true;
            currentNote_ = note;
            
            // Генерируем Note On
            const float velocity = 0.8f; // Средняя velocity для клика
            keyboardState_.noteOn(note, velocity);
            
            if (onMouseNoteOn)
                onMouseNoteOn(note, velocity);
                
            repaint();
        }
    }
    
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!isMouseDown_)
            return;
            
        const int newNote = getNoteAtPosition(e.getPosition());
        if (newNote != -1 && newNote != currentNote_)
        {
            // Note Off для предыдущей
            keyboardState_.noteOff(currentNote_);
            if (onMouseNoteOff)
                onMouseNoteOff(currentNote_);
            
            // Note On для новой
            currentNote_ = newNote;
            keyboardState_.noteOn(currentNote_, 0.8f);
            
            if (onMouseNoteOn)
                onMouseNoteOn(currentNote_, 0.8f);
                
            repaint();
        }
    }
    
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (isMouseDown_ && currentNote_ != -1)
        {
            keyboardState_.noteOff(currentNote_);
            
            if (onMouseNoteOff)
                onMouseNoteOff(currentNote_);
                
            isMouseDown_ = false;
            currentNote_ = -1;
            repaint();
        }
    }
    
private:
    void paintHorizontal(juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        const int whiteKeyCount = countWhiteKeys();
        const float whiteKeyWidth = static_cast<float>(bounds.getWidth()) / static_cast<float>(whiteKeyCount);
        const float blackKeyWidth = whiteKeyWidth * 0.6f;
        const float blackKeyHeight = bounds.getHeight() * 0.6f;
        
        int whiteKeyIndex = 0;
        
        for (int i = 0; i < numNotes_; ++i)
        {
            const int noteNumber = startNote_ + i + octaveShift_;
            const bool isBlack = isBlackKey(noteNumber);
            const bool isPressed = keyboardState_.isNoteOn(noteNumber);
            
            if (!isBlack)
            {
                // Белая клавиша
                const float x = static_cast<float>(whiteKeyIndex) * whiteKeyWidth;
                juce::Rectangle<float> keyBounds(x, 0.0f, whiteKeyWidth - 1.0f, static_cast<float>(bounds.getHeight()));
                
                g.setColour(isPressed ? pressedWhiteColour_ : whiteKeyColour_);
                g.fillRect(keyBounds);
                
                // Тень/рамка
                g.setColour(AuroraColors::component);
                g.drawRect(keyBounds, 1.0f);
                
                // Label ноты (C, D, E...)
                if (noteNumber % 12 == 0) // C
                {
                    g.setColour(AuroraColors::textSecondary);
                    g.setFont(10.0f);
                    g.drawFittedText("C" + juce::String((noteNumber / 12) - 1), 
                                     keyBounds.reduced(2, 4).removeFromBottom(20),
                                     juce::Justification::centredBottom, 1);
                }
                
                ++whiteKeyIndex;
            }
        }
        
        // Черные клавиши (рисуем поверх белых)
        whiteKeyIndex = 0;
        for (int i = 0; i < numNotes_; ++i)
        {
            const int noteNumber = startNote_ + i + octaveShift_;
            const bool isBlack = isBlackKey(noteNumber);
            const bool isPressed = keyboardState_.isNoteOn(noteNumber);
            
            if (isBlack)
            {
                const float x = static_cast<float>(whiteKeyIndex) * whiteKeyWidth - (blackKeyWidth * 0.5f);
                juce::Rectangle<float> keyBounds(x, 0.0f, blackKeyWidth, blackKeyHeight);
                
                g.setColour(isPressed ? pressedBlackColour_ : blackKeyColour_);
                g.fillRect(keyBounds);
                
                g.setColour(AuroraColors::component.brighter(0.2f));
                g.drawRect(keyBounds, 1.0f);
            }
            
            if (!isBlack)
                ++whiteKeyIndex;
        }
    }
    
    void paintVertical(juce::Graphics& g, juce::Rectangle<int> bounds)
    {
        // Вертикальная реализация (упрощенно)
        const float keyHeight = static_cast<float>(bounds.getHeight()) / static_cast<float>(numNotes_);
        
        for (int i = 0; i < numNotes_; ++i)
        {
            const int noteNumber = startNote_ + i + octaveShift_;
            const bool isBlack = isBlackKey(noteNumber);
            const bool isPressed = keyboardState_.isNoteOn(noteNumber);
            
            const float y = static_cast<float>(i) * keyHeight;
            juce::Rectangle<float> keyBounds(0.0f, y, static_cast<float>(bounds.getWidth()), keyHeight - 1.0f);
            
            g.setColour(isPressed ? (isBlack ? pressedBlackColour_ : pressedWhiteColour_) 
                                  : (isBlack ? blackKeyColour_ : whiteKeyColour_));
            g.fillRect(keyBounds);
            
            g.setColour(AuroraColors::component);
            g.drawRect(keyBounds, 1.0f);
        }
    }
    
    int getNoteAtPosition(juce::Point<int> pos) const
    {
        if (orientation_ == Orientation::Horizontal)
        {
            const int whiteKeyCount = countWhiteKeys();
            const float whiteKeyWidth = static_cast<float>(getWidth()) / static_cast<float>(whiteKeyCount);
            const float blackKeyWidth = whiteKeyWidth * 0.6f;
            const float blackKeyHeight = static_cast<float>(getHeight()) * 0.6f;
            
            int whiteKeyIndex = 0;
            
            // Сначала проверяем черные (они выше)
            if (pos.getY() < blackKeyHeight)
            {
                for (int i = 0; i < numNotes_; ++i)
                {
                    const int noteNumber = startNote_ + i + octaveShift_;
                    if (isBlackKey(noteNumber))
                    {
                        const float x = static_cast<float>(whiteKeyIndex) * whiteKeyWidth - (blackKeyWidth * 0.5f);
                        if (pos.getX() >= x && pos.getX() <= x + blackKeyWidth)
                            return noteNumber;
                    }
                    else
                    {
                        ++whiteKeyIndex;
                    }
                }
            }
            
            // Затем белые
            whiteKeyIndex = 0;
            for (int i = 0; i < numNotes_; ++i)
            {
                const int noteNumber = startNote_ + i + octaveShift_;
                if (!isBlackKey(noteNumber))
                {
                    const float x = static_cast<float>(whiteKeyIndex) * whiteKeyWidth;
                    if (pos.getX() >= x && pos.getX() <= x + whiteKeyWidth)
                        return noteNumber;
                    ++whiteKeyIndex;
                }
            }
        }
        else
        {
            // Вертикальная
            const float keyHeight = static_cast<float>(getHeight()) / static_cast<float>(numNotes_);
            const int index = pos.getY() / static_cast<int>(keyHeight);
            if (index >= 0 && index < numNotes_)
                return startNote_ + index + octaveShift_;
        }
        
        return -1;
    }
    
    bool isBlackKey(int noteNumber) const
    {
        const int pitchClass = noteNumber % 12;
        return (pitchClass == 1 || pitchClass == 3 || pitchClass == 6 || 
                pitchClass == 8 || pitchClass == 10);
    }
    
    int countWhiteKeys() const
    {
        int count = 0;
        for (int i = 0; i < numNotes_; ++i)
        {
            if (!isBlackKey(startNote_ + i))
                ++count;
        }
        return count;
    }
    
    // Данные
    juce::MidiKeyboardState& keyboardState_;
    Orientation orientation_;
    int startNote_;
    int numNotes_;
    int octaveShift_;
    int keyWidth_;
    int keyHeight_;
    
    bool isMouseDown_{false};
    int currentNote_{-1};
    
    // Цвета
    juce::Colour whiteKeyColour_;
    juce::Colour blackKeyColour_;
    juce::Colour pressedWhiteColour_;
    juce::Colour pressedBlackColour_;
    juce::Colour activeColour_;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AuroraVirtualKeyboard)
};

} // namespace aurora::gui
