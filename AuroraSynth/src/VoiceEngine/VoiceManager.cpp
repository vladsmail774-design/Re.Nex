// ============================================================================
// AuroraSynth Voice Engine Implementation
// ============================================================================

#include "VoiceManager.h"
#include <cstring>
#include <cmath>

namespace Aurora::VoiceEngine
{

using namespace Aurora::Core;
using namespace Aurora::DSP;

// ============================================================================
// ADSREnvelope Implementation
// ============================================================================

ADSREnvelope::ADSREnvelope() noexcept
{
    std::memset(simdBuffer_, 0, sizeof(simdBuffer_));
}

void ADSREnvelope::initialize(float sampleRate) noexcept
{
    sampleRate_ = sampleRate;
    samplesPerSecond_ = sampleRate;
    paramSmoothCoeff_ = 1.0f / (sampleRate * 0.01f); // 10ms сглаживание
    reset();
}

void ADSREnvelope::startNote() noexcept
{
    if (stage_ == Stage::Idle || stage_ == Stage::Finished)
    {
        stage_ = Stage::Attack;
        currentValue_ = 0.0f;
        holdCounter_ = 0.0f;
        
        // Предвычисление коэффициентов
        if (params_.attackTime > 0.0f)
        {
            attackCoeff_ = 1.0f / (params_.attackTime * samplesPerSecond_);
        }
        else
        {
            attackCoeff_ = 1.0f; // Мгновенная атака
        }
        
        holdSamples_ = params_.holdTime * samplesPerSecond_;
        
        if (params_.curveType == CurveType::Exponential && params_.decayTime > 0.0f)
        {
            decayCoeff_ = calculateExpCoefficient(params_.decayTime);
        }
        else
        {
            decayCoeff_ = 1.0f / (params_.decayTime * samplesPerSecond_ + 0.0001f);
        }
    }
}

void ADSREnvelope::stopNote() noexcept
{
    if (stage_ != Stage::Idle && stage_ != Stage::Finished)
    {
        stage_ = Stage::Release;
        
        // Предвычисление коэффициента release
        if (params_.curveType == CurveType::Exponential)
        {
            releaseCoeff_ = calculateExpCoefficient(params_.releaseTime);
        }
        else
        {
            releaseCoeff_ = 1.0f / (params_.releaseTime * samplesPerSecond_ + 0.0001f);
        }
    }
}

void ADSREnvelope::reset() noexcept
{
    stage_ = Stage::Idle;
    currentValue_ = 0.0f;
    holdCounter_ = 0.0f;
    paramsChanging_ = false;
}

float ADSREnvelope::processSample() noexcept
{
    // Сглаживание параметров если они меняются
    if (paramsChanging_)
    {
        params_.attackTime += (targetParams_.attackTime - params_.attackTime) * paramSmoothCoeff_;
        params_.holdTime += (targetParams_.holdTime - params_.holdTime) * paramSmoothCoeff_;
        params_.decayTime += (targetParams_.decayTime - params_.decayTime) * paramSmoothCoeff_;
        params_.sustainLevel += (targetParams_.sustainLevel - params_.sustainLevel) * paramSmoothCoeff_;
        params_.releaseTime += (targetParams_.releaseTime - params_.releaseTime) * paramSmoothCoeff_;
        
        // Проверка завершения сглаживания
        if (std::abs(params_.attackTime - targetParams_.attackTime) < 0.0001f &&
            std::abs(params_.holdTime - targetParams_.holdTime) < 0.0001f &&
            std::abs(params_.decayTime - targetParams_.decayTime) < 0.0001f &&
            std::abs(params_.sustainLevel - targetParams_.sustainLevel) < 0.0001f &&
            std::abs(params_.releaseTime - targetParams_.releaseTime) < 0.0001f)
        {
            params_ = targetParams_;
            paramsChanging_ = false;
        }
    }
    
    float newValue = currentValue_;
    
    switch (stage_)
    {
        case Stage::Attack:
        {
            if (params_.curveType == CurveType::Exponential)
            {
                // Экспоненциальная атака: y = 1 - e^(-x)
                newValue += attackCoeff_ * (1.0f - currentValue_);
            }
            else
            {
                // Линейная атака
                newValue += attackCoeff_;
            }
            
            if (newValue >= 1.0f)
            {
                newValue = 1.0f;
                
                if (params_.holdTime > 0.0f)
                {
                    stage_ = Stage::Hold;
                    holdCounter_ = 0.0f;
                }
                else if (params_.decayTime > 0.0f)
                {
                    stage_ = Stage::Decay;
                }
                else
                {
                    stage_ = Stage::Sustain;
                }
            }
            break;
        }
        
        case Stage::Hold:
        {
            holdCounter_ += 1.0f;
            if (holdCounter_ >= holdSamples_)
            {
                stage_ = Stage::Decay;
            }
            break;
        }
        
        case Stage::Decay:
        {
            if (params_.curveType == CurveType::Exponential)
            {
                newValue -= decayCoeff_ * currentValue_;
            }
            else
            {
                newValue -= decayCoeff_;
            }
            
            if (newValue <= params_.sustainLevel)
            {
                newValue = params_.sustainLevel;
                stage_ = Stage::Sustain;
            }
            break;
        }
        
        case Stage::Sustain:
        {
            newValue = params_.sustainLevel;
            break;
        }
        
        case Stage::Release:
        {
            if (params_.curveType == CurveType::Exponential)
            {
                newValue -= releaseCoeff_ * currentValue_;
            }
            else
            {
                newValue -= releaseCoeff_;
            }
            
            if (newValue <= 0.0001f)
            {
                newValue = 0.0f;
                stage_ = Stage::Finished;
            }
            break;
        }
        
        default:
            break;
    }
    
    // Clamp значения
    currentValue_ = juce::jlimit(0.0f, 1.0f, newValue);
    return currentValue_;
}

void ADSREnvelope::processBlock(float* output, int numSamples) noexcept
{
    // SIMD оптимизация для обработки блока
    #if JUCE_USE_SIMD
    const int simdSize = 8; // AVX2 обрабатывает 8 float за такт
    int i = 0;
    
    for (; i <= numSamples - simdSize; i += simdSize)
    {
        // Обрабатываем 8 семплов за раз
        float values[simdSize];
        for (int j = 0; j < simdSize; ++j)
        {
            values[j] = processSample();
        }
        
        // Записываем в выходной буфер
        juce::copyFromWithStride(output + i, values, 1, simdSize);
    }
    
    // Остаток
    for (; i < numSamples; ++i)
    {
        output[i] = processSample();
    }
    #else
    for (int i = 0; i < numSamples; ++i)
    {
        output[i] = processSample();
    }
    #endif
}

void ADSREnvelope::setParameters(const Parameters& params) noexcept
{
    if (!params.isValid())
        return;
    
    targetParams_ = params;
    paramsChanging_ = true;
    
    // Пересчет коэффициентов при изменении параметров
    if (params_.attackTime > 0.0f)
    {
        attackCoeff_ = 1.0f / (params_.attackTime * samplesPerSecond_);
    }
    
    if (params_.curveType == CurveType::Exponential && params_.decayTime > 0.0f)
    {
        decayCoeff_ = calculateExpCoefficient(params_.decayTime);
    }
}

void ADSREnvelope::setParametersImmediate(const Parameters& params) noexcept
{
    if (!params.isValid())
        return;
    
    params_ = params;
    paramsChanging_ = false;
    
    // Непосредственный пересчет коэффициентов
    if (params_.attackTime > 0.0f)
    {
        attackCoeff_ = 1.0f / (params_.attackTime * samplesPerSecond_);
    }
    else
    {
        attackCoeff_ = 1.0f;
    }
    
    holdSamples_ = params_.holdTime * samplesPerSecond_;
    
    if (params_.curveType == CurveType::Exponential && params_.decayTime > 0.0f)
    {
        decayCoeff_ = calculateExpCoefficient(params_.decayTime);
    }
    else
    {
        decayCoeff_ = 1.0f / (params_.decayTime * samplesPerSecond_ + 0.0001f);
    }
}

float ADSREnvelope::calculateExpCoefficient(float timeSeconds) const noexcept
{
    // Экспоненциальный коэффициент: e^(-1/time)
    if (timeSeconds <= 0.0f)
        return 1.0f;
    
    const float t = timeSeconds * samplesPerSecond_;
    return 1.0f - std::exp(-1.0f / t);
}

// ============================================================================
// VoicePool Implementation
// ============================================================================

VoicePool::VoicePool(size_t maxVoices)
    : voices_(maxVoices)
{
    // Инициализация всех голосов
    for (size_t i = 0; i < maxVoices; ++i)
    {
        voices_[i].voiceId = static_cast<uint32_t>(i);
        voices_[i].status = VoiceState::Status::Free;
        freeVoices_.set(i);
    }
}

void VoicePool::initialize(float sampleRate) noexcept
{
    const juce::ScopedLock lock(poolLock_);
    
    for (auto& voice : voices_)
    {
        voice.amplitudeEnvelope.initialize(sampleRate);
        voice.filterEnvelope.initialize(sampleRate);
        voice.pitchEnvelope.initialize(sampleRate);
    }
}

VoiceState* VoicePool::allocateVoice(uint8_t midiNote, uint8_t velocity) noexcept
{
    const juce::ScopedLock lock(poolLock_);
    
    int32_t voiceIndex = -1;
    
    // Поиск свободного голоса согласно стратегии
    switch (allocationStrategy_)
    {
        case AllocationStrategy::FirstAvailable:
        {
            // Быстрый поиск первого свободного бита
            for (size_t i = 0; i < freeVoices_.size(); ++i)
            {
                if (freeVoices_.test(i))
                {
                    voiceIndex = static_cast<int32_t>(i);
                    break;
                }
            }
            break;
        }
        
        case AllocationStrategy::LowestVoice:
        {
            for (size_t i = 0; i < freeVoices_.size(); ++i)
            {
                if (freeVoices_.test(i))
                {
                    voiceIndex = static_cast<int32_t>(i);
                    break;
                }
            }
            break;
        }
        
        case AllocationStrategy::RoundRobin:
        {
            // Круговой выбор
            size_t startIndex = nextRoundRobinIndex_;
            for (size_t i = 0; i < freeVoices_.size(); ++i)
            {
                size_t index = (startIndex + i) % freeVoices_.size();
                if (freeVoices_.test(index))
                {
                    voiceIndex = static_cast<int32_t>(index);
                    nextRoundRobinIndex_ = (index + 1) % freeVoices_.size();
                    break;
                }
            }
            break;
        }
        
        case AllocationStrategy::Random:
        {
            // Случайный выбор среди свободных
            std::vector<size_t> freeIndices;
            for (size_t i = 0; i < freeVoices_.size(); ++i)
            {
                if (freeVoices_.test(i))
                    freeIndices.push_back(i);
            }
            
            if (!freeIndices.empty())
            {
                const auto dist = std::uniform_int_distribution<size_t>(0, freeIndices.size() - 1);
                voiceIndex = static_cast<int32_t>(freeIndices[dist(juce::Random::getSystemRandom())]);
            }
            break;
        }
    }
    
    // Если нет свободных голосов - кража
    if (voiceIndex < 0)
    {
        voiceIndex = findVoiceToSteal();
        
        if (voiceIndex >= 0)
        {
            totalSteals_.fetch_add(1, std::memory_order_relaxed);
            voices_[voiceIndex].status = VoiceState::Status::Stolen;
            freeVoices_.set(voiceIndex);
        }
    }
    
    if (voiceIndex < 0)
        return nullptr;
    
    // Инициализация голоса
    auto& voice = voices_[voiceIndex];
    freeVoices_.reset(voiceIndex);
    
    voice.status = VoiceState::Status::Active;
    voice.midiNote = midiNote;
    voice.velocity = velocity;
    voice.normalizedVelocity = static_cast<float>(velocity) / 127.0f;
    voice.noteFrequency = VoiceManager::calculateNoteFrequency(midiNote);
    voice.noteOnTime = globalAgeCounter_;
    voice.age = globalAgeCounter_;
    voice.samplePosition = 0.0;
    voice.gain = 1.0f;
    voice.pan = 0.5f;
    
    // Сброс и запуск конвертов
    voice.amplitudeEnvelope.reset();
    voice.amplitudeEnvelope.startNote();
    
    voice.filterEnvelope.reset();
    voice.filterEnvelope.startNote();
    
    voice.pitchEnvelope.reset();
    voice.pitchEnvelope.startNote();
    
    activeVoiceCount_.fetch_add(1, std::memory_order_relaxed);
    totalAllocations_.fetch_add(1, std::memory_order_relaxed);
    
    updateAgeCounter();
    
    return &voice;
}

void VoicePool::releaseVoice(uint32_t voiceId) noexcept
{
    if (voiceId >= voices_.size())
        return;
    
    const juce::ScopedLock lock(poolLock_);
    
    auto& voice = voices_[voiceId];
    if (voice.status != VoiceState::Status::Free)
    {
        voice.status = VoiceState::Status::Released;
        voice.noteOffTime = globalAgeCounter_;
        
        // Запуск release стадии
        voice.amplitudeEnvelope.stopNote();
        voice.filterEnvelope.stopNote();
        voice.pitchEnvelope.stopNote();
    }
}

void VoicePool::releaseAllVoices() noexcept
{
    const juce::ScopedLock lock(poolLock_);
    
    for (auto& voice : voices_)
    {
        if (voice.status != VoiceState::Status::Free)
        {
            voice.status = VoiceState::Status::Released;
            voice.amplitudeEnvelope.stopNote();
        }
        freeVoices_.set(voice.voiceId);
    }
    
    activeVoiceCount_.store(0, std::memory_order_relaxed);
}

void VoicePool::releaseNotesFor(uint8_t midiNote) noexcept
{
    const juce::ScopedLock lock(poolLock_);
    
    for (auto& voice : voices_)
    {
        if (voice.midiNote == midiNote && voice.status != VoiceState::Status::Free)
        {
            voice.status = VoiceState::Status::Released;
            voice.noteOffTime = globalAgeCounter_;
            voice.amplitudeEnvelope.stopNote();
        }
    }
}

VoiceState* VoicePool::getVoice(uint32_t voiceId) noexcept
{
    if (voiceId >= voices_.size())
        return nullptr;
    return &voices_[voiceId];
}

const VoiceState* VoicePool::getVoice(uint32_t voiceId) const noexcept
{
    if (voiceId >= voices_.size())
        return nullptr;
    return &voices_[voiceId];
}

std::vector<VoiceState*> VoicePool::getActiveVoices() noexcept
{
    const juce::ScopedLock lock(poolLock_);
    
    std::vector<VoiceState*> active;
    active.reserve(activeVoiceCount_.load());
    
    for (auto& voice : voices_)
    {
        if (voice.status == VoiceState::Status::Active || 
            voice.status == VoiceState::Status::Released)
        {
            active.push_back(&voice);
        }
    }
    
    return active;
}

std::vector<const VoiceState*> VoicePool::getActiveVoices() const noexcept
{
    const juce::ScopedLock lock(poolLock_);
    
    std::vector<const VoiceState*> active;
    active.reserve(activeVoiceCount_.load());
    
    for (const auto& voice : voices_)
    {
        if (voice.status == VoiceState::Status::Active || 
            voice.status == VoiceState::Status::Released)
        {
            active.push_back(&voice);
        }
    }
    
    return active;
}

int32_t VoicePool::findVoiceToSteal() noexcept
{
    int32_t stealIndex = -1;
    uint64_t bestScore = UINT64_MAX;
    
    // Поиск кандидата на кражу согласно стратегии
    for (size_t i = 0; i < voices_.size(); ++i)
    {
        const auto& voice = voices_[i];
        if (voice.status == VoiceState::Status::Free)
            continue;
        
        uint64_t score = 0;
        
        switch (stealStrategy_)
        {
            case StealStrategy::OldestNoteOff:
            {
                // Приоритет: голоса с отпущенной нотой, затем самые старые
                if (voice.status == VoiceState::Status::Released)
                {
                    score = voice.noteOffTime;
                }
                else
                {
                    score = voice.noteOnTime + (UINT64_MAX / 2);
                }
                break;
            }
            
            case StealStrategy::OldestNoteOn:
            {
                score = voice.noteOnTime;
                break;
            }
            
            case StealStrategy::LowestVelocity:
            {
                // Инвертируем velocity для поиска минимального
                score = static_cast<uint64_t>(255 - voice.velocity);
                break;
            }
            
            case StealStrategy::Random:
            {
                score = static_cast<uint64_t>(juce::Random::getSystemRandom().nextInt());
                break;
            }
        }
        
        if (score < bestScore)
        {
            bestScore = score;
            stealIndex = static_cast<int32_t>(i);
        }
    }
    
    return stealIndex;
}

void VoicePool::resetStatistics() noexcept
{
    totalAllocations_.store(0, std::memory_order_relaxed);
    totalSteals_.store(0, std::memory_order_relaxed);
}

// ============================================================================
// VoiceManager Implementation
// ============================================================================

VoiceManager::VoiceManager(const Config& config)
    : config_(config)
    , voicePool_(config.maxVoices)
{
    std::fill(activeNotes_.begin(), activeNotes_.end(), false);
    std::fill(lastVelocities_.begin(), lastVelocities_.end(), 0);
}

Result VoiceManager::initialize() noexcept
{
    if (initialized_.load())
        return Result::ok();
    
    // Инициализация пула голосов
    voicePool_.initialize(config_.sampleRate);
    
    // Установка стратегий
    voicePool_.setAllocationStrategy(config_.allocStrategy);
    voicePool_.setStealStrategy(config_.stealStrategy);
    
    initialized_.store(true, std::memory_order_release);
    
    AURORA_LOG_INFO("VoiceManager initialized with {} voices", config_.maxVoices);
    
    return Result::ok();
}

void VoiceManager::handleNoteOn(uint8_t midiNote, uint8_t velocity, uint64_t timestamp) noexcept
{
    if (!initialized_.load(std::memory_order_acquire))
        return;
    
    if (midiNote >= 128 || velocity == 0)
    {
        handleNoteOff(midiNote, velocity, timestamp);
        return;
    }
    
    const juce::ScopedLock lock(managerLock_);
    
    activeNotes_[midiNote] = true;
    lastVelocities_[midiNote] = velocity;
    
    // Аллокация голоса
    auto* voice = allocateVoiceInternal(midiNote, velocity);
    
    if (voice)
    {
        stats_.notesPlayed++;
        stats_.voiceAllocations++;
        
        const size_t currentActive = voicePool_.getActiveVoiceCount();
        if (currentActive > stats_.maxPolyphonyReached)
        {
            stats_.maxPolyphonyReached = currentActive;
        }
    }
    
    AURORA_LOG_DEBUG("Note On: MIDI={}, Velocity={}, Voice allocated={}", 
                     midiNote, velocity, voice != nullptr);
}

void VoiceManager::handleNoteOff(uint8_t midiNote, uint8_t /*velocity*/, uint64_t /*timestamp*/) noexcept
{
    if (!initialized_.load(std::memory_order_acquire))
        return;
    
    if (midiNote >= 128)
        return;
    
    const juce::ScopedLock lock(managerLock_);
    
    activeNotes_[midiNote] = false;
    
    // Освобождение голосов для этой ноты
    voicePool_.releaseNotesFor(midiNote);
    
    AURORA_LOG_DEBUG("Note Off: MIDI={}", midiNote);
}

void VoiceManager::handleAllNotesOff() noexcept
{
    if (!initialized_.load(std::memory_order_acquire))
        return;
    
    const juce::ScopedLock lock(managerLock_);
    
    voicePool_.releaseAllVoices();
    std::fill(activeNotes_.begin(), activeNotes_.end(), false);
    
    AURORA_LOG_INFO("All Notes Off");
}

void VoiceManager::handleAllSoundOff() noexcept
{
    handleAllNotesOff();
}

VoiceState* VoiceManager::allocateVoiceInternal(uint8_t midiNote, uint8_t velocity) noexcept
{
    return voicePool_.allocateVoice(midiNote, velocity);
}

float VoiceManager::calculateNoteFrequency(uint8_t midiNote) noexcept
{
    // Формула: f = 440 * 2^((note-69)/12)
    constexpr float A4_FREQUENCY = 440.0f;
    constexpr float A4_MIDI_NOTE = 69.0f;
    
    const float semitones = static_cast<float>(midiNote) - A4_MIDI_NOTE;
    return A4_FREQUENCY * std::pow(2.0f, semitones / 12.0f);
}

void VoiceManager::renderBlock(juce::AudioBuffer<float>& buffer, int numSamples) noexcept
{
    if (!initialized_.load(std::memory_order_acquire))
        return;
    
    if (numSamples <= 0)
        return;
    
    const juce::ScopedLock lock(managerLock_);
    
    // Получение активных голосов
    auto activeVoices = voicePool_.getActiveVoices();
    
    if (activeVoices.empty())
    {
        buffer.clear();
        totalSamplesRendered_.fetch_add(numSamples, std::memory_order_relaxed);
        return;
    }
    
    const int numChannels = buffer.getNumChannels();
    
    // Рендеринг каждого голоса
    for (auto* voice : activeVoices)
    {
        if (voice->status == VoiceState::Status::Free)
            continue;
        
        // Обработка конверта амплитуды
        float envelopeValue = voice->amplitudeEnvelope.processSample();
        
        // Проверка завершения голоса
        if (!voice->amplitudeEnvelope.isActive() && 
            voice->status == VoiceState::Status::Released)
        {
            voice->status = VoiceState::Status::Free;
            voicePool_.freeVoices_.set(voice->voiceId);
            voicePool_.activeVoiceCount_.fetch_sub(1, std::memory_order_relaxed);
            continue;
        }
        
        // Применение增益 и панорамирования
        const float leftGain = envelopeValue * voice->gain * (1.0f - voice->pan);
        const float rightGain = envelopeValue * voice->gain * voice->pan;
        
        // Здесь будет рендеринг семпла/синтеза
        // Пока просто добавляем тишину (заглушка до реализации Sampler Engine)
        
        // Примечание: полный рендеринг будет реализован в Sampler Engine
    }
    
    // Обновление статистики
    stats_.activeVoices = voicePool_.getActiveVoiceCount();
    totalSamplesRendered_.fetch_add(numSamples, std::memory_order_relaxed);
    stats_.totalSamplesProcessed = totalSamplesRendered_.load();
}

VoiceManager::Statistics VoiceManager::getStatistics() const noexcept
{
    const juce::ScopedLock lock(managerLock_);
    
    Statistics currentStats = stats_;
    currentStats.activeVoices = voicePool_.getActiveVoiceCount();
    currentStats.voicesStolen = voicePool_.getTotalSteals();
    
    return currentStats;
}

void VoiceManager::resetStatistics() noexcept
{
    const juce::ScopedLock lock(managerLock_);
    
    stats_ = Statistics();
    voicePool_.resetStatistics();
    totalSamplesRendered_.store(0, std::memory_order_relaxed);
}

void VoiceManager::updateConfig(const Config& newConfig) noexcept
{
    const juce::ScopedLock lock(managerLock_);
    
    config_ = newConfig;
    voicePool_.setAllocationStrategy(config_.allocStrategy);
    voicePool_.setStealStrategy(config_.stealStrategy);
    
    AURORA_LOG_INFO("VoiceManager config updated: maxVoices={}", config_.maxVoices);
}

} // namespace Aurora::VoiceEngine
