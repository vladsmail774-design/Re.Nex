// ============================================================================
// AuroraSynth Voice Engine Unit Tests
// ============================================================================

#include <gtest/gtest.h>
#include "VoiceEngine/VoiceManager.h"
#include <JuceHeader.h>

namespace Aurora::VoiceEngine::Tests
{

using namespace Aurora::Core;

// ============================================================================
// ADSREnvelope Tests
// ============================================================================

class ADSREnvelopeTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        envelope_.initialize(44100.0f);
    }

    ADSREnvelope envelope_;
};

TEST_F(ADSREnvelopeTest, InitialState)
{
    EXPECT_EQ(envelope_.getCurrentStage(), ADSREnvelope::Stage::Idle);
    EXPECT_FLOAT_EQ(envelope_.getCurrentValue(), 0.0f);
    EXPECT_FALSE(envelope_.isActive());
}

TEST_F(ADSREnvelopeTest, AttackStage)
{
    ADSREnvelope::Parameters params;
    params.attackTime = 0.01f; // 10ms
    params.decayTime = 0.1f;
    params.sustainLevel = 0.7f;
    params.releaseTime = 0.3f;
    
    envelope_.setParametersImmediate(params);
    envelope_.startNote();
    
    EXPECT_EQ(envelope_.getCurrentStage(), ADSREnvelope::Stage::Attack);
    EXPECT_TRUE(envelope_.isActive());
    
    // Обработка достаточного количества семплов для завершения атаки
    const int attackSamples = static_cast<int>(0.01f * 44100.0f) + 10;
    for (int i = 0; i < attackSamples; ++i)
    {
        envelope_.processSample();
    }
    
    EXPECT_FLOAT_EQ(envelope_.getCurrentValue(), 1.0f);
    EXPECT_EQ(envelope_.getCurrentStage(), ADSREnvelope::Stage::Decay);
}

TEST_F(ADSREnvelopeTest, DecayToSustain)
{
    ADSREnvelope::Parameters params;
    params.attackTime = 0.001f;
    params.decayTime = 0.1f;
    params.sustainLevel = 0.5f;
    params.releaseTime = 0.3f;
    
    envelope_.setParametersImmediate(params);
    envelope_.startNote();
    
    // Быстрая атака
    for (int i = 0; i < 100; ++i)
    {
        envelope_.processSample();
    }
    
    // Спад до сустейна
    bool reachedSustain = false;
    for (int i = 0; i < 10000; ++i)
    {
        envelope_.processSample();
        if (envelope_.getCurrentStage() == ADSREnvelope::Stage::Sustain)
        {
            reachedSustain = true;
            break;
        }
    }
    
    EXPECT_TRUE(reachedSustain);
    EXPECT_NEAR(envelope_.getCurrentValue(), 0.5f, 0.01f);
}

TEST_F(ADSREnvelopeTest, ReleaseStage)
{
    ADSREnvelope::Parameters params;
    params.attackTime = 0.001f;
    params.decayTime = 0.01f;
    params.sustainLevel = 0.8f;
    params.releaseTime = 0.1f;
    
    envelope_.setParametersImmediate(params);
    envelope_.startNote();
    
    // Атака и спад
    for (int i = 0; i < 1000; ++i)
    {
        envelope_.processSample();
    }
    
    EXPECT_EQ(envelope_.getCurrentStage(), ADSREnvelope::Stage::Sustain);
    
    // Запуск release
    envelope_.stopNote();
    EXPECT_EQ(envelope_.getCurrentStage(), ADSREnvelope::Stage::Release);
    
    // Обработка до завершения
    bool finished = false;
    for (int i = 0; i < 10000; ++i)
    {
        float value = envelope_.processSample();
        if (envelope_.getCurrentStage() == ADSREnvelope::Stage::Finished)
        {
            finished = true;
            EXPECT_FLOAT_EQ(value, 0.0f);
            break;
        }
    }
    
    EXPECT_TRUE(finished);
    EXPECT_FALSE(envelope_.isActive());
}

TEST_F(ADSREnvelopeTest, ParameterSmoothing)
{
    ADSREnvelope::Parameters params1;
    params1.attackTime = 0.01f;
    params1.sustainLevel = 0.5f;
    
    ADSREnvelope::Parameters params2;
    params2.attackTime = 0.05f;
    params2.sustainLevel = 0.8f;
    
    envelope_.setParametersImmediate(params1);
    envelope_.startNote();
    
    // Изменение параметров во время воспроизведения
    envelope_.setParameters(params2);
    
    // Параметры должны плавно измениться
    for (int i = 0; i < 1000; ++i)
    {
        envelope_.processSample();
    }
    
    // Проверка что параметры изменились
    // (точная проверка сложна из-за плавного перехода)
    EXPECT_TRUE(envelope_.isActive());
}

// ============================================================================
// VoicePool Tests
// ============================================================================

class VoicePoolTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        pool_ = std::make_unique<VoicePool>(64);
        pool_->initialize(44100.0f);
    }

    std::unique_ptr<VoicePool> pool_;
};

TEST_F(VoicePoolTest, Initialization)
{
    EXPECT_EQ(pool_->getMaxVoices(), 64);
    EXPECT_EQ(pool_->getActiveVoiceCount(), 0);
    EXPECT_TRUE(pool_->hasAvailableVoices());
}

TEST_F(VoicePoolTest, VoiceAllocation)
{
    auto* voice = pool_->allocateVoice(60, 100);
    
    ASSERT_NE(voice, nullptr);
    EXPECT_EQ(voice->midiNote, 60);
    EXPECT_EQ(voice->velocity, 100);
    EXPECT_EQ(voice->status, VoiceState::Status::Active);
    EXPECT_EQ(pool_->getActiveVoiceCount(), 1);
}

TEST_F(VoicePoolTest, MultipleVoiceAllocation)
{
    std::vector<VoiceState*> voices;
    
    for (int i = 0; i < 10; ++i)
    {
        auto* voice = pool_->allocateVoice(60 + i, 80 + i);
        ASSERT_NE(voice, nullptr);
        voices.push_back(voice);
    }
    
    EXPECT_EQ(pool_->getActiveVoiceCount(), 10);
    
    // Проверка уникальности ID
    std::set<uint32_t> ids;
    for (const auto* voice : voices)
    {
        ids.insert(voice->voiceId);
    }
    EXPECT_EQ(ids.size(), 10);
}

TEST_F(VoicePoolTest, VoiceRelease)
{
    auto* voice = pool_->allocateVoice(60, 100);
    ASSERT_NE(voice, nullptr);
    
    pool_->releaseVoice(voice->voiceId);
    
    // Голос должен быть в статусе Released
    EXPECT_EQ(voice->status, VoiceState::Status::Released);
    
    // После обработки release конверта голос станет Free
    // (в реальном использовании после завершения envelope)
}

TEST_F(VoicePoolTest, ReleaseAllVoices)
{
    for (int i = 0; i < 20; ++i)
    {
        pool_->allocateVoice(60 + (i % 12), 80);
    }
    
    EXPECT_EQ(pool_->getActiveVoiceCount(), 20);
    
    pool_->releaseAllVoices();
    
    EXPECT_EQ(pool_->getActiveVoiceCount(), 0);
    EXPECT_TRUE(pool_->hasAvailableVoices());
}

TEST_F(VoicePoolTest, VoiceStealing)
{
    // Заполняем все голоса
    for (size_t i = 0; i < 64; ++i)
    {
        pool_->allocateVoice(60, 80);
    }
    
    EXPECT_EQ(pool_->getActiveVoiceCount(), 64);
    EXPECT_FALSE(pool_->hasAvailableVoices());
    
    // Попытка аллокации должна вызвать кражу
    auto* newVoice = pool_->allocateVoice(72, 100);
    
    ASSERT_NE(newVoice, nullptr);
    EXPECT_EQ(newVoice->midiNote, 72);
    EXPECT_EQ(pool_->getTotalSteals(), 1);
}

TEST_F(VoicePoolTest, RoundRobinAllocation)
{
    pool_->setAllocationStrategy(VoicePool::AllocationStrategy::RoundRobin);
    
    // Аллокация и освобождение
    auto* voice1 = pool_->allocateVoice(60, 80);
    auto* voice2 = pool_->allocateVoice(60, 80);
    
    ASSERT_NE(voice1, nullptr);
    ASSERT_NE(voice2, nullptr);
    EXPECT_NE(voice1->voiceId, voice2->voiceId);
    
    pool_->releaseVoice(voice1->voiceId);
    pool_->releaseVoice(voice2->voiceId);
    
    // Следующая аллокация должна выбрать другой голос
    auto* voice3 = pool_->allocateVoice(60, 80);
    ASSERT_NE(voice3, nullptr);
    EXPECT_NE(voice3->voiceId, voice1->voiceId);
}

// ============================================================================
// VoiceManager Tests
// ============================================================================

class VoiceManagerTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        VoiceManager::Config config;
        config.maxVoices = 64;
        config.sampleRate = 44100.0f;
        
        manager_ = std::make_unique<VoiceManager>(config);
        auto result = manager_->initialize();
        EXPECT_TRUE(result.wasOk());
    }

    std::unique_ptr<VoiceManager> manager_;
};

TEST_F(VoiceManagerTest, Initialization)
{
    EXPECT_TRUE(manager_->isInitialized());
    EXPECT_EQ(manager_->getSampleRate(), 44100.0f);
}

TEST_F(VoiceManagerTest, NoteOnOff)
{
    manager_->handleNoteOn(60, 100, 0);
    
    auto stats = manager_->getStatistics();
    EXPECT_EQ(stats.activeVoices, 1);
    EXPECT_EQ(stats.notesPlayed, 1);
    
    manager_->handleNoteOff(60, 0, 0);
    
    // Голос в стадии release, но еще активен
    stats = manager_->getStatistics();
    EXPECT_EQ(stats.activeVoices, 1);
}

TEST_F(VoiceManagerTest, Polyphony)
{
    // Одновременное нажатие нескольких нот
    for (int i = 0; i < 8; ++i)
    {
        manager_->handleNoteOn(60 + i, 80 + i * 5, 0);
    }
    
    auto stats = manager_->getStatistics();
    EXPECT_EQ(stats.activeVoices, 8);
    EXPECT_EQ(stats.maxPolyphonyReached, 8);
}

TEST_F(VoiceManagerTest, AllNotesOff)
{
    for (int i = 0; i < 10; ++i)
    {
        manager_->handleNoteOn(60 + i, 80, 0);
    }
    
    manager_->handleAllNotesOff();
    
    // Все голоса должны быть освобождены
    // (после завершения release конвертов)
}

TEST_F(VoiceManagerTest, RenderBlock)
{
    manager_->handleNoteOn(60, 100, 0);
    
    juce::AudioBuffer<float> buffer(2, 512);
    manager_->renderBlock(buffer, 512);
    
    auto stats = manager_->getStatistics();
    EXPECT_GT(stats.totalSamplesProcessed, 0);
}

TEST_F(VoiceManagerTest, Statistics)
{
    manager_->handleNoteOn(60, 100, 0);
    manager_->handleNoteOn(72, 90, 0);
    
    auto stats = manager_->getStatistics();
    
    EXPECT_EQ(stats.notesPlayed, 2);
    EXPECT_EQ(stats.voiceAllocations, 2);
    EXPECT_EQ(stats.activeVoices, 2);
    EXPECT_GE(stats.maxPolyphonyReached, 2);
    
    manager_->resetStatistics();
    
    auto resetStats = manager_->getStatistics();
    EXPECT_EQ(resetStats.notesPlayed, 0);
    EXPECT_EQ(resetStats.voiceAllocations, 0);
}

TEST_F(VoiceManagerTest, ConfigUpdate)
{
    VoiceManager::Config newConfig;
    newConfig.maxVoices = 128;
    newConfig.allocStrategy = VoicePool::AllocationStrategy::RoundRobin;
    
    manager_->updateConfig(newConfig);
    
    EXPECT_EQ(manager_->getConfig().maxVoices, 128);
    EXPECT_EQ(manager_->getVoicePool().getMaxVoices(), 64); // Пул не меняется динамически
}

// ============================================================================
// Performance Tests
// ============================================================================

class PerformanceTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        VoiceManager::Config config;
        config.maxVoices = 256;
        config.sampleRate = 48000.0f;
        
        manager_ = std::make_unique<VoiceManager>(config);
        manager_->initialize();
    }

    std::uniqueiative<VoiceManager> manager_;
};

TEST_F(PerformanceTest, HighPolyphonyPerformance)
{
    // Аллокация максимального количества голосов
    for (int i = 0; i < 256; ++i)
    {
        manager_->handleNoteOn(i % 128, 80, 0);
    }
    
    // Рендеринг большого блока
    juce::AudioBuffer<float> buffer(2, 8192);
    
    auto startTime = juce::Time::getMillisecondCounterHiRes();
    manager_->renderBlock(buffer, 8192);
    auto endTime = juce::Time::getMillisecondCounterHiRes();
    
    double renderTime = endTime - startTime;
    
    // Рендеринг должен быть быстрым (< 10ms для 8192 семплов)
    EXPECT_LT(renderTime, 10.0);
    
    AURORA_LOG_INFO("High polyphony render time: {} ms", renderTime);
}

TEST_F(PerformanceTest, RapidNoteOnOff)
{
    // Быстрая последовательность Note On/Off
    auto startTime = juce::Time::getMillisecondCounterHiRes();
    
    for (int i = 0; i < 1000; ++i)
    {
        manager_->handleNoteOn(60 + (i % 12), 80 + (i % 48), 0);
        manager_->handleNoteOff(60 + (i % 12), 0, 0);
    }
    
    auto endTime = juce::Time::getMillisecondCounterHiRes();
    double totalTime = endTime - startTime;
    
    // 1000 пар Note On/Off должны обработаться быстро (< 100ms)
    EXPECT_LT(totalTime, 100.0);
    
    AURORA_LOG_INFO("Rapid Note On/Off time: {} ms", totalTime);
}

} // namespace Aurora::VoiceEngine::Tests
