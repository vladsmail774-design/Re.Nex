/*
  ==============================================================================
   AuroraXY pad.h
   AuroraSynth Professional VST3 - XY Pad для модуляции
   ==============================================================================
   
   Автор: AuroraDev Team
   Описание:
     Двухмерная сенсорная панель для управления двумя параметрами одновременно.
     Используется для:
     - Управления макросами (X и Y оси).
     - Визуализации позиции в modulation matrix.
     - Интерактивного дизайна звука (например, фильтр + резонанс).
     
   Лицензия: Proprietary Commercial License
  ==============================================================================
*/

#pragma once
#include <JuceHeader.h>
#include "AuroraLookAndFeel.h"

namespace aurora::gui
{

/**
 * @brief Двухмерный XY Pad для одновременного управления двумя параметрами.
 * 
 * Поддерживает мультитач (до 2 точек), отображение траектории,
 * кастомные темы и snap-to-grid.
 */
class AuroraXYPad : public juce::Component
{
public:
    /** Режим работы. */
    enum class Mode
    {
        SinglePoint,    // Одна точка управления
        DualPoint,      // Две независимые точки (мультитач)
        DrawMode        // Режим рисования кривой (для LFO envelope)
    };

    /** Конструктор.
     * @param name Имя контрола (для tooltip).
     * @param mode Режим работы.
     */
    AuroraXYPad(const juce::String& name = {}, Mode mode = Mode::SinglePoint)
        : name_(name),
          mode_(mode),
          xValue_(0.5f),
          yValue_(0.5f),
          xValue2_(0.5f),
          yValue2_(0.5f),
          isDragging_(false),
          dragPointIndex_(0),
          showGrid_(true),
          snapToGrid_(false),
          gridSize_(0.1f)
    {
        setTooltip(name);
        setMouseCursor(juce::MouseCursor::CrosshairCursor);
        
        // Цвета
        bgColour_ = AuroraColors::component;
        gridColour_ = AuroraColors::knobTrack;
        pointColour_ = AuroraColors::accentCyan;
        point2Colour_ = AuroraColors::accentPurple;
        trailColour_ = AuroraColors::accentCyan.withAlpha(0.3f);
    }
    
    ~AuroraXYPad() override = default;
    
    /** Установить текущие значения (0.0 - 1.0). */
    void setValues(float x, float y, int pointIndex = 0)
    {
        const float clampedX = juce::jlimit(0.0f, 1.0f, x);
        const float clampedY = juce::jlimit(0.0f, 1.0f, y);
        
        if (pointIndex == 0)
        {
            xValue_ = clampedX;
            yValue_ = clampedY;
        }
        else
        {
            xValue2_ = clampedX;
            yValue2_ = clampedY;
        }
        
        repaint();
    }
    
    /** Получить текущие значения. */
    juce::Point<float> getValues(int pointIndex = 0) const
    {
        if (pointIndex == 0)
            return {xValue_, yValue_};
        else
            return {xValue2_, yValue2_};
    }
    
    /** Callback при изменении значения.
     * Параметры: pointIndex, x, y
     */
    std::function<void(int, float, float)> onValueChanged;
    
    /** Установить режим работы. */
    void setMode(Mode mode)
    {
        mode_ = mode;
        repaint();
    }
    
    /** Включить/выключить сетку. */
    void setShowGrid(bool show)
    {
        showGrid_ = show;
        repaint();
    }
    
    /** Включить/выключить привязку к сетке. */
    void setSnapToGrid(bool snap)
    {
        snapToGrid_ = snap;
    }
    
    /** Установить размер ячейки сетки (0.0 - 1.0). */
    void setGridSize(float size)
    {
        gridSize_ = juce::jlimit(0.01f, 1.0f, size);
        repaint();
    }
    
    /** Установить цвета. */
    void setColours(juce::Colour background,
                    juce::Colour grid,
                    juce::Colour point1,
                    juce::Colour point2 = {})
    {
        bgColour_ = background;
        gridColour_ = grid;
        pointColour_ = point1;
        if (!point2.isTransparent())
            point2Colour_ = point2;
        repaint();
    }
    
    /** Очистить траекторию (для draw mode). */
    void clearTrail()
    {
        trailPoints_.clear();
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        
        // Фон
        g.setColour(bgColour_);
        g.fillRoundedRectangle(bounds, 4.0f);
        
        // Сетка
        if (showGrid_)
            drawGrid(g, bounds);
        
        // Траектория (для draw mode)
        if (mode_ == Mode::DrawMode && !trailPoints_.empty())
            drawTrail(g, bounds);
        
        // Точки управления
        drawPoint(g, bounds, xValue_, yValue_, pointColour_, 0);
        
        if (mode_ == Mode::DualPoint)
            drawPoint(g, bounds, xValue2_, yValue2_, point2Colour_, 1);
        
        // Label
        if (!name_.isEmpty())
        {
            g.setColour(AuroraColors::textSecondary);
            g.setFont(11.0f);
            g.drawFittedText(name_, bounds.reduced(4).removeFromTop(16),
                             juce::Justification::centredTop, 1);
        }
    }
    
    void mouseDown(const juce::MouseEvent& e) override
    {
        startDrag(e.getPosition());
    }
    
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!isDragging_)
            return;
            
        const auto values = screenToValue(e.getPosition());
        
        if (dragPointIndex_ == 0)
        {
            xValue_ = values.x;
            yValue_ = values.y;
            
            if (mode_ == Mode::DrawMode)
                trailPoints_.push_back(values);
        }
        else
        {
            xValue2_ = values.x;
            yValue2_ = values.y;
        }
        
        if (onValueChanged)
            onValueChanged(dragPointIndex_, values.x, values.y);
            
        repaint();
    }
    
    void mouseUp(const juce::MouseEvent& e) override
    {
        isDragging_ = false;
        dragPointIndex_ = 0;
    }
    
    void resized() override
    {
        // Не требуется, используем относительные координаты
    }
    
private:
    void drawGrid(juce::Graphics& g, juce::Rectangle<float> bounds)
    {
        g.setColour(gridColour_);
        
        const float stepX = bounds.getWidth() * gridSize_;
        const float stepY = bounds.getHeight() * gridSize_;
        
        // Вертикальные линии
        for (float x = bounds.getX(); x <= bounds.getRight(); x += stepX)
        {
            g.drawLine(x, bounds.getY(), x, bounds.getBottom(), 1.0f);
        }
        
        // Горизонтальные линии
        for (float y = bounds.getY(); y <= bounds.getBottom(); y += stepY)
        {
            g.drawLine(bounds.getX(), y, bounds.getRight(), y, 1.0f);
        }
    }
    
    void drawPoint(juce::Graphics& g, juce::Rectangle<float> bounds,
                   float xNorm, float yNorm, juce::Colour colour, int index)
    {
        const float x = bounds.getX() + xNorm * bounds.getWidth();
        const float y = bounds.getY() + (1.0f - yNorm) * bounds.getHeight(); // Y инвертирован
        
        // Свечение
        g.setColour(colour.withAlpha(0.3f));
        g.fillEllipse(x - 10, y - 10, 20, 20);
        
        // Основная точка
        g.setColour(colour);
        g.fillEllipse(x - 6, y - 6, 12, 12);
        
        // Белая обводка
        g.setColour(juce::Colours::white);
        g.drawEllipse(x - 6, y - 6, 12, 12, 1.5f);
        
        // Номер точки (для dual mode)
        if (mode_ == Mode::DualPoint)
        {
            g.setColour(juce::Colours::black);
            g.setFont(10.0f);
            g.drawFittedText(juce::String(index), 
                             juce::Rectangle<int>(static_cast<int>(x - 5), static_cast<int>(y - 5), 10, 10),
                             juce::Justification::centred, 1);
        }
    }
    
    void drawTrail(juce::Graphics& g, juce::Rectangle<float> bounds)
    {
        if (trailPoints_.size() < 2)
            return;
            
        juce::Path path;
        const auto first = trailPoints_[0];
        const float startX = bounds.getX() + first.x * bounds.getWidth();
        const float startY = bounds.getY() + (1.0f - first.y) * bounds.getHeight();
        
        path.startNewSubPath(startX, startY);
        
        for (size_t i = 1; i < trailPoints_.size(); ++i)
        {
            const auto p = trailPoints_[i];
            const float x = bounds.getX() + p.x * bounds.getWidth();
            const float y = bounds.getY() + (1.0f - p.y) * bounds.getHeight();
            path.lineTo(x, y);
        }
        
        g.setColour(trailColour_);
        g.strokePath(path, juce::PathStrokeType(2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    
    void startDrag(juce::Point<int> pos)
    {
        // Определяем, какую точку тащим (ближайшую)
        const float dist1 = distanceToPos(pos, xValue_, yValue_);
        const float dist2 = distanceToPos(pos, xValue2_, yValue2_);
        
        if (mode_ == Mode::DualPoint && dist2 < dist1)
        {
            dragPointIndex_ = 1;
        }
        else
        {
            dragPointIndex_ = 0;
        }
        
        isDragging_ = true;
        
        // Сразу обновляем позицию
        const auto values = screenToValue(pos);
        if (dragPointIndex_ == 0)
        {
            xValue_ = values.x;
            yValue_ = values.y;
        }
        else
        {
            xValue2_ = values.x;
            yValue2_ = values.y;
        }
        
        if (onValueChanged)
            onValueChanged(dragPointIndex_, values.x, values.y);
            
        repaint();
    }
    
    juce::Point<float> screenToValue(juce::Point<int> screenPos) const
    {
        const auto bounds = getLocalBounds().toFloat();
        
        float x = static_cast<float>(screenPos.getX() - bounds.getX()) / bounds.getWidth();
        float y = 1.0f - static_cast<float>(screenPos.getY() - bounds.getY()) / bounds.getHeight();
        
        x = juce::jlimit(0.0f, 1.0f, x);
        y = juce::jlimit(0.0f, 1.0f, y);
        
        // Snap to grid
        if (snapToGrid_ && gridSize_ > 0.0f)
        {
            x = std::round(x / gridSize_) * gridSize_;
            y = std::round(y / gridSize_) * gridSize_;
            x = juce::jlimit(0.0f, 1.0f, x);
            y = juce::jlimit(0.0f, 1.0f, y);
        }
        
        return {x, y};
    }
    
    float distanceToPos(juce::Point<int> pos, float xNorm, float yNorm) const
    {
        const auto bounds = getLocalBounds().toFloat();
        const float x = bounds.getX() + xNorm * bounds.getWidth();
        const float y = bounds.getY() + (1.0f - yNorm) * bounds.getHeight();
        
        return pos.getDistanceFrom({static_cast<int>(x), static_cast<int>(y)});
    }
    
    // Данные
    juce::String name_;
    Mode mode_;
    
    float xValue_, yValue_;       // Точка 1
    float xValue2_, yValue2_;     // Точка 2
    
    bool isDragging_;
    int dragPointIndex_;
    
    bool showGrid_;
    bool snapToGrid_;
    float gridSize_;
    
    std::vector<juce::Point<float>> trailPoints_;
    
    // Цвета
    juce::Colour bgColour_;
    juce::Colour gridColour_;
    juce::Colour pointColour_;
    juce::Colour point2Colour_;
    juce::Colour trailColour_;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AuroraXYPad)
};

} // namespace aurora::gui
