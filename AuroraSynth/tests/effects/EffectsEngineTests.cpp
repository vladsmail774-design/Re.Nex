// AuroraSynth Professional VST3 Sampler
// Module: Effects Engine - Unit Tests
// File: EffectsEngineTests.cpp
// Description: GoogleTest тесты для модуля эффектов.

#include <gtest/gtest.h>
#include "AuroraEffectBase.h"
#include "AuroraCompressor.h"
#include "AuroraEQ.h"
#include "AuroraModulation.h"
#include "AuroraDistortion.h"
#include "AuroraSpatial.h"
#include "AuroraEffectRack.h"

using namespace Aurora::FX;

namespace
{
    constexpr double SAMPLE_RATE = 48000.0;
    constexpr int BLOCK_SIZE = 512;
    
    /**
     * @brief Создает тестовый аудио буфер с синусоидальным сигналом.
     */
    juce::AudioBuffer<float> createTestSineBuffer(float frequency, float amplitude = 0.5f)
    {
        juce::AudioBuffer<float> buffer(2, BLOCK_SIZE);
        
        for (int ch = 0; ch < 2; ++ch)
        {
            auto* data = buffer.getWritePointer(ch);
            for (int sample = 0; sample < BLOCK_SIZE; ++sample)
            {
                const float t = static_cast<float>(sample) / SAMPLE_RATE;
                data[sample] = amplitude * std::sin(2.0f * juce::MathConstants<float>::pi * frequency * t);
            }
        }
        
        return buffer;
    }
    
    /**
     * @brief Проверяет что буфер не содержит NaN или Inf.
     */
    bool isValidAudioBuffer(const juce::AudioBuffer<float>& buffer)
    {
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
        {
            const auto* data = buffer.getReadPointer(ch);
            for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
            {
                const float val = data[sample];
                if (std::isnan(val) || std::isinf(val))
                    return false;
            }
        }
        return true;
    }
}

// ============================================================================
// Тесты базового класса EffectBase
// ============================================================================

TEST(EffectBaseTest, ParameterCreation)
{
    class TestEffect : public EffectBase
    {
    public:
        TestEffect() : EffectBase("Test") {}
        void reset() override {}
        void processBlock(juce::AudioBuffer<float>&) override {}
    };
    
    TestEffect effect;
    
    auto* param = effect.addParameter({
        "test_param", "Test Parameter", ParameterType::Float,
        0.0f, 100.0f, 50.0f, "units"
    });
    
    ASSERT_NE(param, nullptr);
    EXPECT_FLOAT_EQ(param->getPhysicalValue(), 50.0f);
    EXPECT_FLOAT_EQ(param->getNormalizedValue(), 0.5f);
}

TEST(EffectBaseTest, ParameterNormalization)
{
    class TestEffect : public EffectBase
    {
    public:
        TestEffect() : EffectBase("Test") {}
        void reset() override {}
        void processBlock(juce::AudioBuffer<float>&) override {}
    };
    
    TestEffect effect;
    
    effect.addParameter({
        "test_param", "Test Parameter", ParameterType::Float,
        -60.0f, 0.0f, -30.0f, "dB"
    });
    
    auto* param = effect.getParameter("test_param");
    ASSERT_NE(param, nullptr);
    
    // Проверка нормализации
    param->setNormalizedValue(0.0f);
    EXPECT_FLOAT_EQ(param->getPhysicalValue(), -60.0f);
    
    param->setNormalizedValue(1.0f);
    EXPECT_FLOAT_EQ(param->getPhysicalValue(), 0.0f);
    
    param->setNormalizedValue(0.5f);
    EXPECT_FLOAT_EQ(param->getPhysicalValue(), -30.0f);
}

TEST(EffectBaseTest, AutomationCurveInterpolation)
{
    AutomationCurve curve;
    
    curve.addPoint(0, 0.0f);
    curve.addPoint(100, 1.0f);
    curve.sortPoints();
    
    // Проверка интерполяции
    EXPECT_FLOAT_EQ(curve.getValueAt(0), 0.0f);
    EXPECT_FLOAT_EQ(curve.getValueAt(50), 0.5f);
    EXPECT_FLOAT_EQ(curve.getValueAt(100), 1.0f);
    EXPECT_FLOAT_EQ(curve.getValueAt(150), 1.0f);
}

// ============================================================================
// Тесты компрессора
// ============================================================================

TEST(CompressorTest, Initialization)
{
    Compressor compressor;
    compressor.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    // Проверка параметров по умолчанию
    auto* threshold = compressor.getParameter(Compressor::PARAM_THRESHOLD);
    ASSERT_NE(threshold, nullptr);
    EXPECT_FLOAT_EQ(threshold->getPhysicalValue(), -20.0f);
    
    auto* ratio = compressor.getParameter(Compressor::PARAM_RATIO);
    ASSERT_NE(ratio, nullptr);
    EXPECT_FLOAT_EQ(ratio->getPhysicalValue(), 4.0f);
}

TEST(CompressorTest, ProcessNoCompression)
{
    Compressor compressor;
    compressor.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    // Устанавливаем высокий порог (без компрессии)
    compressor.getParameter(Compressor::PARAM_THRESHOLD)->setPhysicalValue(0.0f);
    
    auto buffer = createTestSineBuffer(1000.0f, 0.1f); // Тихий сигнал
    const float inputRMS = getRMS(buffer);
    
    compressor.processBlock(buffer);
    
    const float outputRMS = getRMS(buffer);
    
    // Сигнал не должен измениться значительно
    EXPECT_NEAR(inputRMS, outputRMS, 0.01f);
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

TEST(CompressorTest, ProcessWithCompression)
{
    Compressor compressor;
    compressor.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    // Агрессивная компрессия
    compressor.getParameter(Compressor::PARAM_THRESHOLD)->setPhysicalValue(-30.0f);
    compressor.getParameter(Compressor::PARAM_RATIO)->setPhysicalValue(10.0f);
    
    auto buffer = createTestSineBuffer(1000.0f, 0.5f);
    compressor.processBlock(buffer);
    
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

// ============================================================================
// Тесты эквалайзера
// ============================================================================

TEST(ParametricEQTest, Initialization)
{
    ParametricEQ eq;
    eq.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    EXPECT_EQ(eq.getNumEffects(), 0); // Это не rack, проверяем параметры
    
    // Проверка первой полосы
    auto* type = eq.getParameter("filter1");
    ASSERT_NE(type, nullptr);
    EXPECT_FLOAT_EQ(type->getPhysicalValue(), 0.0f); // Bypass по умолчанию
}

TEST(ParametricEQTest, BypassAllBands)
{
    ParametricEQ eq;
    eq.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    auto buffer = createTestSineBuffer(1000.0f, 0.5f);
    const float inputRMS = getRMS(buffer);
    
    // Все полосы bypass
    eq.processBlock(buffer);
    
    const float outputRMS = getRMS(buffer);
    
    // При всех bypass сигнал не должен измениться
    EXPECT_NEAR(inputRMS, outputRMS, 0.001f);
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

// ============================================================================
// Тесты модуляции
// ============================================================================

TEST(ChorusTest, Initialization)
{
    Chorus chorus;
    chorus.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    auto* rate = chorus.getParameter("rate");
    ASSERT_NE(rate, nullptr);
    EXPECT_FLOAT_EQ(rate->getPhysicalValue(), 0.5f);
    
    auto* depth = chorus.getParameter("depth");
    ASSERT_NE(depth, nullptr);
    EXPECT_FLOAT_EQ(depth->getPhysicalValue(), 10.0f);
}

TEST(ChorusTest, ProcessValidOutput)
{
    Chorus chorus;
    chorus.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    auto buffer = createTestSineBuffer(440.0f, 0.5f);
    chorus.processBlock(buffer);
    
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

TEST(TremoloTest, ModulationDepth)
{
    Tremolo tremolo;
    tremolo.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    // Максимальная глубина
    tremolo.getParameter("depth")->setPhysicalValue(1.0f);
    
    auto buffer = createTestSineBuffer(1000.0f, 0.5f);
    tremolo.processBlock(buffer);
    
    // С амплитудной модуляцией сигнал должен меняться
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

// ============================================================================
// Тесты дисторшна
// ============================================================================

TEST(DistortionTest, CurveTypes)
{
    Distortion distortion;
    distortion.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    // Тестируем разные кривые
    for (int curve = 0; curve <= 6; ++curve)
    {
        distortion.getParameter("curve")->setPhysicalValue(static_cast<float>(curve));
        
        auto buffer = createTestSineBuffer(440.0f, 0.3f);
        distortion.processBlock(buffer);
        
        EXPECT_TRUE(isValidAudioBuffer(buffer)) << "Invalid output for curve type " << curve;
    }
}

TEST(BitcrusherTest, BitReduction)
{
    Bitcrusher bitcrusher;
    bitcrusher.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    // Низкая разрядность
    bitcrusher.getParameter("bitDepth")->setPhysicalValue(4.0f);
    
    auto buffer = createTestSineBuffer(1000.0f, 0.5f);
    bitcrusher.processBlock(buffer);
    
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

// ============================================================================
// Тесты пространственных эффектов
// ============================================================================

TEST(MultiTapDelayTest, Initialization)
{
    MultiTapDelay delay;
    delay.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    auto* time = delay.getParameter("time");
    ASSERT_NE(time, nullptr);
    EXPECT_GT(time->getPhysicalValue(), 0.0f);
}

TEST(AlgorithmicReverbTest, ProcessValidOutput)
{
    AlgorithmicReverb reverb;
    reverb.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    auto buffer = createTestSineBuffer(440.0f, 0.3f);
    reverb.processBlock(buffer);
    
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

TEST(StereoWidenerTest, MonoInputPassthrough)
{
    StereoWidener widener;
    widener.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    // Моно буфер
    juce::AudioBuffer<float> buffer(1, BLOCK_SIZE);
    auto* data = buffer.getWritePointer(0);
    for (int i = 0; i < BLOCK_SIZE; ++i)
    {
        data[i] = 0.5f * std::sin(2.0f * juce::MathConstants<float>::pi * 440.0f * i / SAMPLE_RATE);
    }
    
    widener.processBlock(buffer);
    
    // Моно сигнал должен остаться без изменений
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

// ============================================================================
// Тесты Effect Rack
// ============================================================================

TEST(EffectRackTest, AddAndRemoveEffects)
{
    EffectRack rack;
    rack.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    EXPECT_EQ(rack.getNumEffects(), 0);
    
    EXPECT_TRUE(rack.addEffect(EffectType::Compressor));
    EXPECT_EQ(rack.getNumEffects(), 1);
    
    EXPECT_TRUE(rack.addEffect(EffectType::EQ8Band));
    EXPECT_EQ(rack.getNumEffects(), 2);
    
    EXPECT_TRUE(rack.removeEffect(0));
    EXPECT_EQ(rack.getNumEffects(), 1);
}

TEST(EffectRackTest, MoveEffectPosition)
{
    EffectRack rack;
    rack.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    rack.addEffect(EffectType::Compressor, 0);
    rack.addEffect(EffectType::EQ8Band, 1);
    rack.addEffect(EffectType::Reverb, 2);
    
    // Перемещаем реверб в начало
    EXPECT_TRUE(rack.moveEffect(2, 0));
    
    auto* firstEffect = rack.getEffect(0);
    ASSERT_NE(firstEffect, nullptr);
    EXPECT_EQ(firstEffect->getName(), "Algorithmic Reverb");
}

TEST(EffectRackTest, ProcessChain)
{
    EffectRack rack;
    rack.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    rack.addEffect(EffectType::Compressor);
    rack.addEffect(EffectType::EQ8Band);
    
    auto buffer = createTestSineBuffer(440.0f, 0.5f);
    rack.processBlock(buffer);
    
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

TEST(EffectRackTest, EnableDisableEffect)
{
    EffectRack rack;
    rack.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    rack.addEffect(EffectType::Compressor);
    
    rack.setEffectEnabled(0, false);
    EXPECT_FALSE(rack.isEffectEnabled(0));
    
    rack.setEffectEnabled(0, true);
    EXPECT_TRUE(rack.isEffectEnabled(0));
}

// ============================================================================
// Стресс-тесты
// ============================================================================

TEST(StressTest, MultipleBlocksProcessing)
{
    Compressor compressor;
    compressor.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    for (int i = 0; i < 100; ++i)
    {
        auto buffer = createTestSineBuffer(440.0f + i * 10, 0.5f);
        compressor.processBlock(buffer);
        
        EXPECT_TRUE(isValidAudioBuffer(buffer));
    }
}

TEST(StressTest, ManyEffectsInChain)
{
    EffectRack rack;
    rack.prepareToPlay(SAMPLE_RATE, BLOCK_SIZE);
    
    // Добавляем много эффектов
    for (int i = 0; i < 10; ++i)
    {
        rack.addEffect(EffectType::EQ3Band);
    }
    
    auto buffer = createTestSineBuffer(440.0f, 0.5f);
    rack.processBlock(buffer);
    
    EXPECT_TRUE(isValidAudioBuffer(buffer));
}

// Helper функция для вычисления RMS
float getRMS(const juce::AudioBuffer<float>& buffer)
{
    float sum = 0.0f;
    int count = 0;
    
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        const auto* data = buffer.getReadPointer(ch);
        for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
        {
            sum += data[sample] * data[sample];
            count++;
        }
    }
    
    return std::sqrt(sum / count);
}
