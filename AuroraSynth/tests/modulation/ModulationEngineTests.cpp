#pragma once

/**
 * @file ModulationEngineTests.cpp
 * @brief Unit тесты для модулей системы модуляции.
 * 
 * Тестируемые компоненты:
 * - LFO (все формы волны, синхронизация)
 * - Envelope (ADSR, AHDSR состояния)
 * - ModulationMatrix (применение кривых, накопление)
 * - Arpeggiator (режимы, swing)
 * - StepSequencer (run modes, probability)
 */

#include <gtest/gtest.h>
#include "../../src/modulation/AuroraLFO.h"
#include "../../src/modulation/AuroraEnvelope.h"
#include "../../src/modulation/AuroraModulationMatrix.h"
#include "../../src/modulation/AuroraArpeggiator.h"
#include "../../src/modulation/AuroraStepSequencer.h"
#include <cmath>
#include <vector>

using namespace Aurora::Modulation;

namespace
{

constexpr double SAMPLE_RATE = 44100.0;
constexpr int BUFFER_SIZE = 256;

// ============================================================================
// LFO Tests
// ============================================================================

TEST(LFOTest, SineWaveform_GeneratesCorrectRange)
{
    LFO lfo;
    LFOConfig config;
    config.waveform = LFWaveform::Sine;
    config.frequencyHz = 1.0f;
    config.amplitude = 1.0f;
    config.bias = 0.0f;
    
    lfo.setConfig(config, SAMPLE_RATE);
    
    std::array<float, BUFFER_SIZE> buffer{};
    lfo.processBlock(buffer.data(), BUFFER_SIZE, 120.0, SAMPLE_RATE);
    
    // Проверяем что значения в диапазоне -1..1
    for (int i = 0; i < BUFFER_SIZE; ++i)
    {
        EXPECT_GE(buffer[i], -1.0f - 0.001f);
        EXPECT_LE(buffer[i], 1.0f + 0.001f);
    }
}

TEST(LFOTest, SquareWaveform_HasCorrectLevels)
{
    LFO lfo;
    LFOConfig config;
    config.waveform = LFWaveform::Square;
    config.frequencyHz = 1.0f;
    config.amplitude = 1.0f;
    
    lfo.setConfig(config, SAMPLE_RATE);
    
    std::array<float, BUFFER_SIZE> buffer{};
    lfo.processBlock(buffer.data(), BUFFER_SIZE, 120.0, SAMPLE_RATE);
    
    // Проверяем что значения только +1 или -1
    for (int i = 0; i < BUFFER_SIZE; ++i)
    {
        float val = std::fabs(buffer[i]);
        EXPECT_NEAR(val, 1.0f, 0.001f);
    }
}

TEST(LFOTest, TriangleWaveform_LinearInterpolation)
{
    LFO lfo;
    LFOConfig config;
    config.waveform = LFWaveform::Triangle;
    config.frequencyHz = 1.0f;
    config.amplitude = 1.0f;
    
    lfo.setConfig(config, SAMPLE_RATE);
    
    std::array<float, BUFFER_SIZE> buffer{};
    lfo.processBlock(buffer.data(), BUFFER_SIZE, 120.0, SAMPLE_RATE);
    
    // Проверяем диапазон
    float minVal = buffer[0], maxVal = buffer[0];
    for (int i = 1; i < BUFFER_SIZE; ++i)
    {
        minVal = std::min(minVal, buffer[i]);
        maxVal = std::max(maxVal, buffer[i]);
    }
    
    EXPECT_NEAR(minVal, -1.0f, 0.1f);
    EXPECT_NEAR(maxVal, 1.0f, 0.1f);
}

TEST(LFOTest, SampleAndHold_RandomValues)
{
    LFO lfo;
    LFOConfig config;
    config.waveform = LFWaveform::SampleAndHold;
    config.frequencyHz = 1.0f;
    config.amplitude = 1.0f;
    
    lfo.setConfig(config, SAMPLE_RATE);
    
    std::array<float, BUFFER_SIZE> buffer{};
    lfo.processBlock(buffer.data(), BUFFER_SIZE, 120.0, SAMPLE_RATE);
    
    // Проверяем что значения меняются (есть случайность)
    bool hasDifferentValues = false;
    for (int i = 1; i < BUFFER_SIZE; ++i)
    {
        if (std::fabs(buffer[i] - buffer[i-1]) > 0.001f)
        {
            hasDifferentValues = true;
            break;
        }
    }
    EXPECT_TRUE(hasDifferentValues);
}

TEST(LFOTest, BiasShiftsOutputRange)
{
    LFO lfo;
    LFOConfig config;
    config.waveform = LFWaveform::Sine;
    config.frequencyHz = 1.0f;
    config.amplitude = 1.0f;
    config.bias = 0.5f; // Unipolar
    
    lfo.setConfig(config, SAMPLE_RATE);
    
    std::array<float, BUFFER_SIZE> buffer{};
    lfo.processBlock(buffer.data(), BUFFER_SIZE, 120.0, SAMPLE_RATE);
    
    // С bias 0.5 выход должен быть ~0..2
    for (int i = 0; i < BUFFER_SIZE; ++i)
    {
        EXPECT_GE(buffer[i], -0.1f); // Небольшой допуск
    }
}

TEST(LFOTest, Trigger_ResetsPhase)
{
    LFO lfo;
    LFOConfig config;
    config.waveform = LFWaveform::SawUp;
    config.frequencyHz = 1.0f;
    config.phaseOffset = 0.0f;
    config.retriggerOnNoteOn = true;
    
    lfo.setConfig(config, SAMPLE_RATE);
    
    // Обрабатываем немного чтобы фаза ушла от 0
    std::array<float, 100> buffer{};
    lfo.processBlock(buffer.data(), 100, 120.0, SAMPLE_RATE);
    
    float valBefore = lfo.getCurrentValue();
    
    // Триггер
    lfo.trigger();
    
    // После триггера с SawUp и phaseOffset=0 значение должно быть близко к -1
    float valAfter = lfo.getCurrentValue();
    EXPECT_NEAR(valAfter, -1.0f, 0.1f);
}

// ============================================================================
// Envelope Tests
// ============================================================================

TEST(EnvelopeTest, ADSR_AttackReachesMax)
{
    Envelope env;
    ADSRConfig config;
    config.mode = EnvelopeMode::ADSR;
    config.attackTime = 0.1f;
    config.decayTime = 0.1f;
    config.sustainLevel = 0.5f;
    config.releaseTime = 0.1f;
    
    env.setConfig(config);
    env.setSampleRate(SAMPLE_RATE);
    env.trigger(1.0f);
    
    // Процесс достаточного количества сэмплов для атаки
    std::array<float, BUFFER_SIZE> buffer{};
    env.processBlock(buffer.data(), BUFFER_SIZE);
    
    // Проверяем что значение выросло
    EXPECT_GT(buffer[BUFFER_SIZE - 1], 0.5f);
}

TEST(EnvelopeTest, Envelope_Idle_ReturnsZero)
{
    Envelope env;
    ADSRConfig config;
    env.setConfig(config);
    
    float val = env.processSample();
    EXPECT_EQ(val, 0.0f);
}

TEST(EnvelopeTest, Envelope_Trigger_StartsAttack)
{
    Envelope env;
    ADSRConfig config;
    config.attackTime = 0.01f;
    env.setConfig(config);
    env.setSampleRate(SAMPLE_RATE);
    
    EXPECT_FALSE(env.isActive());
    
    env.trigger(1.0f);
    
    EXPECT_TRUE(env.isActive());
    EXPECT_EQ(env.getCurrentValue(), 0.0f); // Еще не выросла
    
    // Процесс нескольких сэмплов
    for (int i = 0; i < 100; ++i)
    {
        env.processSample();
    }
    
    EXPECT_GT(env.getCurrentValue(), 0.5f);
}

TEST(EnvelopeTest, Envelope_Stop_StartsRelease)
{
    Envelope env;
    ADSRConfig config;
    config.attackTime = 0.01f;
    config.releaseTime = 0.1f;
    env.setConfig(config);
    env.setSampleRate(SAMPLE_RATE);
    
    env.trigger(1.0f);
    
    // Даем атаковаться
    for (int i = 0; i < 1000; ++i)
    {
        env.processSample();
    }
    
    float valBeforeRelease = env.getCurrentValue();
    EXPECT_GT(valBeforeRelease, 0.9f);
    
    env.stop();
    
    // Процесс release
    for (int i = 0; i < 5000; ++i)
    {
        env.processSample();
    }
    
    EXPECT_LT(env.getCurrentValue(), 0.1f);
}

// ============================================================================
// ModulationMatrix Tests
// ============================================================================

TEST(ModulationMatrixTest, AddSlot_IncrementsCount)
{
    ModulationMatrix matrix;
    
    ModulationSlot slot;
    slot.source = ModSource::LFO1;
    slot.depth = 0.5f;
    
    int idx = matrix.addSlot(slot);
    
    EXPECT_EQ(idx, 0);
    EXPECT_EQ(matrix.getNumSlots(), 1);
}

TEST(ModulationMatrixTest, MaxSlots_LimitEnforced)
{
    ModulationMatrix matrix;
    
    for (int i = 0; i < 33; ++i)
    {
        ModulationSlot slot;
        slot.source = ModSource::LFO1;
        matrix.addSlot(slot);
    }
    
    EXPECT_EQ(matrix.getNumSlots(), 32);
}

TEST(ModulationMatrixTest, Process_AccumulatesModulations)
{
    ModulationMatrix matrix;
    
    ModulationSlot slot1;
    slot1.source = ModSource::LFO1;
    slot1.sourceIndex = 0;
    slot1.destinationParameterId = 10;
    slot1.depth = 0.5f;
    slot1.minRange = 0.0f;
    slot1.maxRange = 1.0f;
    
    matrix.addSlot(slot1);
    
    ModulationContext context;
    context.lfoValues[0] = 1.0f; // LFO на максимуме
    
    matrix.process(context);
    
    EXPECT_NEAR(context.parameterModulations[10], 0.5f, 0.001f);
}

TEST(ModulationMatrixTest, ApplyCurve_Exponential_Works)
{
    ModulationMatrix matrix;
    
    float linear = 0.5f;
    float exp = matrix.applyCurve(linear, ModCurve::Exponential);
    
    EXPECT_NEAR(exp, 0.25f, 0.001f); // 0.5^2 = 0.25
}

TEST(ModulationMatrixTest, ApplyCurve_SCurve_Works)
{
    ModulationMatrix matrix;
    
    float val = 0.5f;
    float sCurve = matrix.applyCurve(val, ModCurve::SCurve);
    
    // Smoothstep: 3x^2 - 2x^3 = 3*0.25 - 2*0.125 = 0.75 - 0.25 = 0.5
    EXPECT_NEAR(sCurve, 0.5f, 0.001f);
}

// ============================================================================
// Arpeggiator Tests
// ============================================================================

TEST(ArpeggiatorTest, NoteOn_AddsNote)
{
    Arpeggiator arp;
    ArpeggiatorConfig config;
    config.mode = ArpMode::Up;
    arp.setConfig(config);
    
    arp.noteOn(60, 1.0f, 0);
    
    EXPECT_TRUE(arp.isPlayingArp());
}

TEST(ArpeggiatorTest, NoteOff_RemovesNote)
{
    Arpeggiator arp;
    ArpeggiatorConfig config;
    arp.setConfig(config);
    
    arp.noteOn(60, 1.0f, 0);
    arp.noteOn(64, 1.0f, 0);
    arp.noteOff(60, 0);
    
    // Должна остаться одна нота
    EXPECT_TRUE(arp.isPlayingArp());
}

TEST(ArpeggiatorTest, AllNotesOff_StopsArp)
{
    Arpeggiator arp;
    ArpeggiatorConfig config;
    arp.setConfig(config);
    
    arp.noteOn(60, 1.0f, 0);
    arp.noteOff(60, 0);
    
    EXPECT_FALSE(arp.isPlayingArp());
}

TEST(ArpeggiatorTest, UpMode_SortsNotesAscending)
{
    Arpeggiator arp;
    ArpeggiatorConfig config;
    config.mode = ArpMode::Up;
    arp.setConfig(config);
    
    // Добавляем ноты в обратном порядке
    arp.noteOn(72, 1.0f, 0);
    arp.noteOn(60, 1.0f, 0);
    arp.noteOn(67, 1.0f, 0);
    
    // Проверяем что текущая нота - самая низкая (60)
    arp.processBeat(0.0, 120.0, SAMPLE_RATE);
    
    EXPECT_EQ(arp.getCurrentOutputNote(), 60);
}

// ============================================================================
// StepSequencer Tests
// ============================================================================

TEST(StepSequencerTest, Forward_RunMode_IncrementsStep)
{
    StepSequencer seq;
    StepSequencerConfig config;
    config.runMode = StepRunMode::Forward;
    config.numSteps = 16;
    seq.setConfig(config);
    
    seq.setPlaying(true);
    
    for (int i = 0; i < 10; ++i)
    {
        seq.processBeat(i * 0.25, 120.0);
    }
    
    EXPECT_EQ(seq.getCurrentStep(), 10);
}

TEST(StepSequencerTest, PingPong_ReversesAtEnd)
{
    StepSequencer seq;
    StepSequencerConfig config;
    config.runMode = StepRunMode::PingPong;
    config.numSteps = 4;
    seq.setConfig(config);
    
    seq.setPlaying(true);
    
    // Доходим до конца
    for (int i = 0; i < 10; ++i)
    {
        seq.processBeat(i * 0.25, 120.0);
    }
    
    // После достижения конца должен пойти назад
    int step = seq.getCurrentStep();
    EXPECT_LT(step, 4);
}

TEST(StepSequencerTest, Probability_SkipsSteps)
{
    StepSequencer seq;
    StepSequencerConfig config;
    config.numSteps = 4;
    seq.setConfig(config);
    
    // Устанавливаем вероятность 0 для первого шага
    StepParameter param;
    param.probability = 0.0f;
    seq.setStepParameter(0, param);
    
    seq.setPlaying(true);
    
    const StepParameter* result = seq.processBeat(0.0, 120.0);
    
    // Первый шаг должен быть пропущен
    EXPECT_EQ(result, nullptr);
}

TEST(StepSequencerTest, SetStepParameter_StoresCorrectly)
{
    StepSequencer seq;
    StepSequencerConfig config;
    seq.setConfig(config);
    
    StepParameter param;
    param.velocity = 0.8f;
    param.modulation = 0.5f;
    
    seq.setStepParameter(5, param);
    
    const StepParameter* retrieved = seq.getStepParameter(5);
    ASSERT_NE(retrieved, nullptr);
    EXPECT_NEAR(retrieved->velocity, 0.8f, 0.001f);
    EXPECT_NEAR(retrieved->modulation, 0.5f, 0.001f);
}

} // anonymous namespace
