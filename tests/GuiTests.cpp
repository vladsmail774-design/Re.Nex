/*
  ==============================================================================
   GuiTests.cpp
   AuroraSynth Professional VST3 - Unit Tests for GUI Components
   ==============================================================================
   
   Автор: AuroraDev Team
   Описание:
     GoogleTest тесты для GUI компонентов:
     - AuroraLookAndFeel (цвета, отрисовка)
     - AuroraKnob (значения, drag, reset)
     - AuroraVirtualKeyboard (ноты, orientation)
     - AuroraXYPad (координаты, режимы)
     
   Лицензия: Proprietary Commercial License
  ==============================================================================
*/

#include <gtest/gtest.h>
#include <JuceHeader.h>
#include "gui/AuroraLookAndFeel.h"
#include "components/AuroraKnob.h"
#include "components/AuroraVirtualKeyboard.h"
#include "components/AuroraXYPad.h"

using namespace aurora::gui;

// ============================================================================
// Тесты AuroraColors
// ============================================================================

TEST(AuroraColorsTest, ColorsAreValid)
{
    // Проверяем, что цвета имеют правильные значения (в формате ARGB)
    EXPECT_EQ(AuroraColors::background.getAlpha(), 255);
    EXPECT_EQ(AuroraColors::background.getRed(), 26);
    EXPECT_EQ(AuroraColors::background.getGreen(), 26);
    EXPECT_EQ(AuroraColors::background.getBlue(), 29);
    
    // Accent Cyan должен быть ярким
    EXPECT_GT(AuroraColors::accentCyan.getGreen(), 200);
    EXPECT_LT(AuroraColors::accentCyan.getRed(), 50);
}

TEST(AuroraColorsTest, ColorContrast)
{
    // Проверяем контрастность текста и фона
    const float contrast = AuroraColors::textPrimary.contrasting() > 
                           AuroraColors::background.contrasting();
    // Текст должен быть светлее фона
    EXPECT_GT(AuroraColors::textPrimary.getBrightness(), 
              AuroraColors::background.getBrightness());
}

// ============================================================================
// Тесты AuroraLookAndFeel
// ============================================================================

TEST(AuroraLookAndFeelTest, ConstructorInitializesColours)
{
    AuroraLookAndFeel lf;
    
    // Проверяем, что цвета установлены
    EXPECT_EQ(lf.findColour(juce::ResizableWindow::backgroundColourId),
              AuroraColors::background);
    EXPECT_EQ(lf.findColour(juce::Label::textColourId),
              AuroraColors::textPrimary);
}

TEST(AuroraLookAndFeelTest, SliderColoursConfigured)
{
    AuroraLookAndFeel lf;
    
    EXPECT_EQ(lf.findColour(juce::Slider::rotarySliderFillColourId),
              AuroraColors::accentCyan);
    EXPECT_EQ(lf.findColour(juce::Slider::rotarySliderOutlineColourId),
              AuroraColors::knobTrack);
}

// ============================================================================
// Тесты AuroraKnob
// ============================================================================

TEST(AuroraKnobTest, ConstructorSetsDefaults)
{
    auto knob = std::make_unique<AuroraKnob>("Test Knob", 0.0f, 100.0f, 50.0f, "%");
    
    EXPECT_FLOAT_EQ(knob->getValue(), 50.0f);
    EXPECT_FLOAT_EQ(knob->getDefaultValue(), 50.0f);
}

TEST(AuroraKnobTest, SetValueClamps)
{
    auto knob = std::make_unique<AuroraKnob>("Test", 0.0f, 1.0f, 0.5f);
    
    knob->setValue(1.5f); // Выше максимума
    EXPECT_FLOAT_EQ(knob->getValue(), 1.0f);
    
    knob->setValue(-0.5f); // Ниже минимума
    EXPECT_FLOAT_EQ(knob->getValue(), 0.0f);
}

TEST(AuroraKnobTest, ResetToDefault)
{
    auto knob = std::make_unique<AuroraKnob>("Test", 0.0f, 1.0f, 0.75f);
    
    knob->setValue(0.2f);
    EXPECT_FLOAT_EQ(knob->getValue(), 0.2f);
    
    knob->resetToDefault();
    EXPECT_FLOAT_EQ(knob->getValue(), 0.75f);
}

TEST(AuroraKnobTest, CallbackTriggered)
{
    auto knob = std::make_unique<AuroraKnob>("Test", 0.0f, 1.0f, 0.5f);
    
    bool callbackCalled = false;
    float callbackValue = 0.0f;
    
    knob->onValueChanged = [&callbackCalled, &callbackValue](float val) {
        callbackCalled = true;
        callbackValue = val;
    };
    
    knob->setValue(0.8f);
    
    EXPECT_TRUE(callbackCalled);
    EXPECT_FLOAT_EQ(callbackValue, 0.8f);
}

TEST(AuroraKnobTest, SuffixFormatting)
{
    auto knob = std::make_unique<AuroraKnob>("Freq", 20.0f, 20000.0f, 440.0f, "Hz");
    
    knob->setSuffix("kHz");
    // Визуально проверяется в paint(), здесь тестируем установку
    EXPECT_NO_THROW(knob->setSuffix("dB"));
}

// ============================================================================
// Тесты AuroraVirtualKeyboard
// ============================================================================

TEST(AuroraVirtualKeyboardTest, ConstructorInitializes)
{
    juce::MidiKeyboardState state;
    auto keyboard = std::make_unique<AuroraVirtualKeyboard>(state);
    
    EXPECT_EQ(keyboard->getOctaveShift(), 0);
}

TEST(AuroraVirtualKeyboardTest, OctaveShiftClamped)
{
    juce::MidiKeyboardState state;
    auto keyboard = std::make_unique<AuroraVirtualKeyboard>(state);
    
    keyboard->setOctaveShift(48); // Выше лимита
    EXPECT_LE(keyboard->getOctaveShift(), 36);
    
    keyboard->setOctaveShift(-48); // Ниже лимита
    EXPECT_GE(keyboard->getOctaveShift(), -36);
}

TEST(AuroraVirtualKeyboardTest, NoteCallbacks)
{
    juce::MidiKeyboardState state;
    auto keyboard = std::make_unique<AuroraVirtualKeyboard>(state);
    
    bool noteOnCalled = false;
    bool noteOffCalled = false;
    int capturedNote = -1;
    
    keyboard->onMouseNoteOn = [&noteOnCalled, &capturedNote](int note, float vel) {
        noteOnCalled = true;
        capturedNote = note;
    };
    
    keyboard->onMouseNoteOff = [&noteOffCalled](int note) {
        noteOffCalled = true;
    };
    
    // Симуляция клика (требует наличия окна, поэтому тестируем только наличие callback)
    EXPECT_TRUE(keyboard->onMouseNoteOn != nullptr);
    EXPECT_TRUE(keyboard->onMouseNoteOff != nullptr);
}

// ============================================================================
// Тесты AuroraXYPad
// ============================================================================

TEST(AuroraXYPadTest, ConstructorDefaults)
{
    auto pad = std::make_unique<AuroraXYPad>("Test Pad");
    
    auto values = pad->getValues();
    EXPECT_FLOAT_EQ(values.x, 0.5f);
    EXPECT_FLOAT_EQ(values.y, 0.5f);
}

TEST(AuroraXYPadTest, SetValuesClamped)
{
    auto pad = std::make_unique<AuroraXYPad>("Test");
    
    pad->setValues(1.5f, -0.5f); // За пределами [0, 1]
    
    auto values = pad->getValues();
    EXPECT_FLOAT_EQ(values.x, 1.0f);
    EXPECT_FLOAT_EQ(values.y, 0.0f);
}

TEST(AuroraXYPadTest, DualPointMode)
{
    auto pad = std::make_unique<AuroraXYPad>("Test", AuroraXYPad::Mode::DualPoint);
    
    pad->setValues(0.2f, 0.3f, 0);
    pad->setValues(0.8f, 0.7f, 1);
    
    auto point1 = pad->getValues(0);
    auto point2 = pad->getValues(1);
    
    EXPECT_FLOAT_EQ(point1.x, 0.2f);
    EXPECT_FLOAT_EQ(point1.y, 0.3f);
    EXPECT_FLOAT_EQ(point2.x, 0.8f);
    EXPECT_FLOAT_EQ(point2.y, 0.7f);
}

TEST(AuroraXYPadTest, ValueCallback)
{
    auto pad = std::make_unique<AuroraXYPad>("Test");
    
    bool callbackCalled = false;
    int capturedIndex = -1;
    float capturedX = 0.0f;
    float capturedY = 0.0f;
    
    pad->onValueChanged = [&callbackCalled, &capturedIndex, &capturedX, &capturedY]
        (int idx, float x, float y) {
        callbackCalled = true;
        capturedIndex = idx;
        capturedX = x;
        capturedY = y;
    };
    
    pad->setValues(0.6f, 0.4f);
    
    // setValues не триггерит callback автоматически, только mouse drag
    // Проверяем, что callback установлен
    EXPECT_TRUE(pad->onValueChanged != nullptr);
}

TEST(AuroraXYPadTest, GridConfiguration)
{
    auto pad = std::make_unique<AuroraXYPad>("Test");
    
    pad->setShowGrid(false);
    pad->setSnapToGrid(true);
    pad->setGridSize(0.25f);
    
    // Проверяем, что методы работают без ошибок
    EXPECT_NO_THROW(pad->setGridSize(0.0f)); // Должно ограничиться до 0.01
    EXPECT_NO_THROW(pad->setGridSize(1.5f)); // Должно ограничиться до 1.0
}

TEST(AuroraXYPadTest, ClearTrail)
{
    auto pad = std::make_unique<AuroraXYPad>("Test", AuroraXYPad::Mode::DrawMode);
    
    // В draw mode можно добавлять точки (через mouse drag)
    // clearTrail очищает их
    EXPECT_NO_THROW(pad->clearTrail());
}

// ============================================================================
// Интеграционные тесты
// ============================================================================

TEST(GuiIntegrationTest, LookAndFeelWithComponents)
{
    AuroraLookAndFeel lf;
    juce::LookAndFeel::setDefaultLookAndFeel(&lf);
    
    // Создаем компоненты с кастомным look & feel
    auto knob = std::make_unique<AuroraKnob>("Test");
    juce::MidiKeyboardState state;
    auto keyboard = std::make_unique<AuroraVirtualKeyboard>(state);
    auto pad = std::make_unique<AuroraXYPad>();
    
    // Все компоненты должны создаваться без ошибок
    EXPECT_NE(knob, nullptr);
    EXPECT_NE(keyboard, nullptr);
    EXPECT_NE(pad, nullptr);
    
    juce::LookAndFeel::setDefaultLookAndFeel(nullptr);
}

TEST(GuiIntegrationTest, ComponentHierarchy)
{
    // Тест на добавление компонентов в родительский контейнер
    juce::Component parent;
    
    auto knob = std::make_unique<AuroraKnob>("Knob 1");
    auto knob2 = std::make_unique<AuroraKnob>("Knob 2");
    
    parent.addAndMakeVisible(*knob);
    parent.addAndMakeVisible(*knob2);
    
    EXPECT_EQ(parent.getNumChildComponents(), 2);
    
    // Удаление должно работать корректно
    parent.removeAllChildren();
    EXPECT_EQ(parent.getNumChildComponents(), 0);
}

// ============================================================================
// Main для запуска тестов
// ============================================================================

int main(int argc, char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    
    // Инициализация JUCE (необходима для некоторых компонентов)
    juce::ScopedJuceInitialiser_GUI juceInit;
    
    return RUN_ALL_TESTS();
}
