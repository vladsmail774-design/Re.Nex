/*
 * AuroraSynth Audio Loader
 * Поддержка форматов: WAV, AIFF, FLAC, OGG, NKSF
 * 
 * NKSF (Native Instruments KONTAKT Sample Format):
 * - Основан на RIFF
 * - Чанки: 'snAm' (имя), 'srAt' (частота), 'biDe' (битность), 'daTa' (данные)
 * - Поддержка сжатия NCW (требуется дополнительный декодер, здесь базовая поддержка PCM)
 */

#pragma once

#include <JuceHeader.h>
#include "../Core/AuroraTypes.h"
#include "../Core/AuroraConstants.h"
#include "../Utils/Logger.h"
#include <memory>
#include <vector>
#include <string>

namespace Aurora::Audio
{

/**
 * @brief Структура метаданных семпла
 */
struct SampleMetadata
{
    juce::String filePath;
    juce::String fileName;
    double sampleRate = 44100.0;
    int bitsPerSample = 16;
    int numChannels = 2;
    int64 totalSamples = 0;
    float lengthSeconds = 0.0f;
    
    // Для авто-маппинга
    int detectedRootNote = 60; // C4 по умолчанию
    int detectedLoopStart = 0;
    int detectedLoopEnd = 0;
    bool hasLoop = false;
    
    // Специфично для NKSF
    bool isCompressedNCW = false;
    juce::String originalName;
};

/**
 * @brief Интерфейс декодера формата
 */
class FormatDecoder
{
public:
    virtual ~FormatDecoder() = default;
    virtual bool canDecode(const juce::File& file) const = 0;
    virtual Result<std::unique_ptr<juce::AudioBuffer<float>>> decode(const juce::File& file, SampleMetadata& metadata) = 0;
    virtual juce::String getFormatName() const = 0;
};

/**
 * @brief Декодер OGG Vorbis
 * Использует встроенный JUCE OggVorbisAudioFormat или libogg/libvorbis
 */
class OggDecoder : public FormatDecoder
{
public:
    bool canDecode(const juce::File& file) const override
    {
        return file.hasFileExtension("ogg");
    }

    juce::String getFormatName() const override { return "OGG Vorbis"; }

    Result<std::unique_ptr<juce::AudioBuffer<float>>> decode(const juce::File& file, SampleMetadata& metadata) override
    {
        LOG_INFO("Decoding OGG: " << file.getFullPathName().toStdString());
        
        std::unique_ptr<juce::AudioFormatReader> reader(nullptr);
        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats(); // Регистрирует OGG если собран с поддержкой
        
        // Явная регистрация OGG если не доступна в basic
        if (!formatManager.findFormatForFile(file))
        {
            // Попытка использовать встроенный OggVorbisFormat если доступен в JUCE
            #if JUCE_USE_OGGVORBIS
            formatManager.registerFormat(new juce::OggVorbisAudioFormat(), true);
            #else
            return Result<std::unique_ptr<juce::AudioBuffer<float>>>::fail("OGG support not compiled in JUCE");
            #endif
        }

        reader.reset(formatManager.createReaderFor(file));
        if (!reader)
            return Result<std::unique_ptr<juce::AudioBuffer<float>>>::fail("Cannot create reader for OGG");

        metadata.sampleRate = reader->sampleRate;
        metadata.bitsPerSample = static_cast<int>(reader->bitsPerSample);
        metadata.numChannels = static_cast<int>(reader->numChannels);
        metadata.totalSamples = static_cast<int64>(reader->lengthInSamples);
        metadata.lengthSeconds = static_cast<float>(metadata.totalSamples / metadata.sampleRate);
        metadata.fileName = file.getFileName();
        metadata.filePath = file.getFullPathName();

        auto buffer = std::make_unique<juce::AudioBuffer<float>>(reader->numChannels, static_cast<int>(reader->lengthInSamples));
        if (!reader->read(buffer.get(), 0, static_cast<int>(reader->lengthInSamples), 0, true, true))
            return Result<std::unique_ptr<juce::AudioBuffer<float>>>::fail("Read error");

        return Result<std::unique_ptr<juce::AudioBuffer<float>>>::success(std::move(buffer));
    }
};

/**
 * @brief Декодер NKSF (Native Instruments KONTAKT Sample Format)
 * Парсит RIFF структуру напрямую
 */
class NksfDecoder : public FormatDecoder
{
public:
    bool canDecode(const juce::File& file) const override
    {
        return file.hasFileExtension("nksf") || file.hasFileExtension("ncw");
    }

    juce::String getFormatName() const override { return "NKSF/NCW"; }

    Result<std::unique_ptr<juce::AudioBuffer<float>>> decode(const juce::File& file, SampleMetadata& metadata) override
    {
        LOG_INFO("Parsing NKSF: " << file.getFullPathName().toStdString());

        juce::FileInputStream stream(file);
        if (!stream.openedOk())
            return Result<std::unique_ptr<juce::AudioBuffer<float>>>::fail("Cannot open NKSF file");

        // Читаем RIFF заголовок
        char riffTag[4];
        stream.read(riffTag, 4);
        if (strncmp(riffTag, "RIFF", 4) != 0)
            return Result<std::unique_ptr<juce::AudioBuffer<float>>>::fail("Invalid NKSF: Missing RIFF tag");

        uint32_t fileSize = stream.readIntUnsigned();
        char nksfTag[4];
        stream.read(nksfTag, 4);
        if (strncmp(nksfTag, "NKSF", 4) != 0 && strncmp(nksfTag, "NCW ", 4) != 0)
            return Result<std::unique_ptr<juce::AudioBuffer<float>>>::fail("Invalid NKSF: Missing NKSF/NCW tag");

        metadata.isCompressedNCW = (strncmp(nksfTag, "NCW ", 4) == 0);
        if (metadata.isCompressedNCW)
        {
            LOG_WARN("NCW compression detected. Full decompression requires proprietary library. Attempting raw PCM extraction.");
            // В продакшене здесь нужен вызов библиотеки декомпрессии NI
            // Пока пытаемся читать как PCM если есть дамп
        }

        // Парсим чанки
        bool foundData = false;
        int channels = 2;
        int sampleRate = 44100;
        int bits = 16;
        int64 dataPos = 0;
        int64 dataSize = 0;

        while (stream.getPosition() < file.getSize() - 8)
        {
            char chunkId[4];
            stream.read(chunkId, 4);
            uint32_t chunkSize = stream.readIntUnsigned();
            
            std::string idStr(chunkId, 4);
            
            if (idStr == "snAm") // Имя
            {
                juce::String name;
                for (int i = 0; i < chunkSize; ++i)
                {
                    char c = stream.readByte();
                    if (c != 0) name += c;
                }
                metadata.originalName = name;
                metadata.fileName = name;
            }
            else if (idStr == "srAt") // Sample Rate
            {
                sampleRate = stream.readInt();
                metadata.sampleRate = sampleRate;
            }
            else if (idStr == "biDe") // Bit Depth
            {
                bits = stream.readInt();
                metadata.bitsPerSample = bits;
            }
            else if (idStr == "chNo") // Channels
            {
                channels = stream.readInt();
                metadata.numChannels = channels;
            }
            else if (idStr == "daTa" || idStr == "dlTa") // Данные
            {
                dataPos = stream.getPosition();
                dataSize = chunkSize;
                foundData = true;
                // Не читаем сразу, сначала соберем метаданные
                stream.setPosition(dataPos + dataSize); 
                continue; 
            }
            else
            {
                // Пропускаем неизвестные чанки
                stream.setPosition(stream.getPosition() + chunkSize);
            }
            
            // Выравнивание по четной границе (RIFF standard)
            if (chunkSize % 2 != 0)
                stream.setPosition(stream.getPosition() + 1);
        }

        if (!foundData || dataSize == 0)
            return Result<std::unique_ptr<juce::AudioBuffer<float>>>::fail("No audio data chunk found in NKSF");

        // Чтение данных
        // Упрощенная логика: предполагаем 16-bit PCM Little Endian
        if (bits != 16 && bits != 24 && bits != 32)
            return Result<std::unique_ptr<juce::AudioBuffer<float>>>::fail("Unsupported bit depth in NKSF: " + std::to_string(bits));

        int64 numSamples = dataSize / (channels * (bits / 8));
        metadata.totalSamples = numSamples;
        metadata.lengthSeconds = static_cast<float>(numSamples / sampleRate);

        auto buffer = std::make_unique<juce::AudioBuffer<float>>(channels, static_cast<int>(numSamples));
        
        stream.setPosition(dataPos);
        
        // Чтение и конвертация в Float
        // Оптимизировано через SIMD в реальной версии
        for (int ch = 0; ch < channels; ++ch)
        {
            float* channelData = buffer->getWritePointer(ch);
            
            // Сложный случай чересстрочной записи (interleaved) в NKSF
            // Обычно данные хранятся планарно или интерливно. NKSF часто планарно по чанкам.
            // Если чанк один на все каналы - он интерливный.
            // Для упрощения считаем интерливным если один чанк daTa.
            
            if (channels == 1)
            {
                for (int64 i = 0; i < numSamples; ++i)
                {
                    if (bits == 16)
                    {
                        int16_t val = stream.readShort();
                        channelData[i] = val / 32768.0f;
                    }
                    else if (bits == 24)
                    {
                        // 24-bit read
                        uint8_t b1 = stream.readByte();
                        uint8_t b2 = stream.readByte();
                        uint8_t b3 = stream.readByte();
                        int32_t val = (b3 << 16) | (b2 << 8) | b1;
                        if (val & 0x800000) val |= 0xFF000000; // Sign extend
                        channelData[i] = val / 8388608.0f;
                    }
                    else if (bits == 32)
                    {
                        int32_t val = stream.readInt();
                        channelData[i] = val / 2147483648.0f;
                    }
                }
            }
            else
            {
                // Интерливное чтение для многоканальных
                stream.setPosition(dataPos); // Сброс
                std::vector<uint8_t> tempBuffer(dataSize);
                stream.read(tempBuffer.data(), dataSize);
                
                // Деливиринг
                int bytesPerSample = bits / 8;
                int frameSize = bytesPerSample * channels;
                
                for (int64 i = 0; i < numSamples; ++i)
                {
                    size_t offset = i * frameSize + ch * bytesPerSample;
                    if (bits == 16)
                    {
                        int16_t val = *reinterpret_cast<int16_t*>(&tempBuffer[offset]);
                        channelData[i] = val / 32768.0f;
                    }
                    else if (bits == 24)
                    {
                        int32_t val = (tempBuffer[offset+2] << 16) | (tempBuffer[offset+1] << 8) | tempBuffer[offset];
                        if (val & 0x800000) val |= 0xFF000000;
                        channelData[i] = val / 8388608.0f;
                    }
                    else if (bits == 32)
                    {
                        int32_t val = *reinterpret_cast<int32_t*>(&tempBuffer[offset]);
                        channelData[i] = val / 2147483648.0f;
                    }
                }
            }
        }

        return Result<std::unique_ptr<juce::AudioBuffer<float>>>::success(std::move(buffer));
    }
};

/**
 * @brief Фабрика загрузчиков
 */
class AudioLoader
{
public:
    AudioLoader()
    {
        decoders.push_back(std::make_unique<NksfDecoder>());
        decoders.push_back(std::make_unique<OggDecoder>());
        // JUCE встроенные форматы добавляются отдельно
    }

    Result<std::pair<std::unique_ptr<juce::AudioBuffer<float>>, SampleMetadata>> load(const juce::File& file)
    {
        SampleMetadata metadata;
        metadata.filePath = file.getFullPathName();
        metadata.fileName = file.getFileName();

        // Проверка специфичных декодеров
        for (auto& decoder : decoders)
        {
            if (decoder->canDecode(file))
            {
                auto result = decoder->decode(file, metadata);
                if (result.succeeded())
                {
                    return Result<std::pair<std::unique_ptr<juce::AudioBuffer<float>>, SampleMetadata>>::success(
                        std::make_pair(std::move(result.value()), metadata)
                    );
                }
                else
                {
                    return Result<std::pair<std::unique_ptr<juce::AudioBuffer<float>>, SampleMetadata>>::fail(
                        "Decoder failed: " + result.error().message
                    );
                }
            }
        }

        // Fallback на стандартные форматы JUCE (WAV, AIFF, FLAC)
        juce::AudioFormatManager formatManager;
        formatManager.registerBasicFormats();
        
        std::unique_ptr<juce::AudioFormatReader> reader(formatManager.createReaderFor(file));
        if (!reader)
            return Result<std::pair<std::unique_ptr<juce::AudioBuffer<float>>, SampleMetadata>>::fail("Unknown format or unsupported codec");

        metadata.sampleRate = reader->sampleRate;
        metadata.bitsPerSample = static_cast<int>(reader->bitsPerSample);
        metadata.numChannels = static_cast<int>(reader->numChannels);
        metadata.totalSamples = static_cast<int64>(reader->lengthInSamples);
        metadata.lengthSeconds = static_cast<float>(metadata.totalSamples / metadata.sampleRate);

        auto buffer = std::make_unique<juce::AudioBuffer<float>>(reader->numChannels, static_cast<int>(reader->lengthInSamples));
        if (!reader->read(buffer.get(), 0, static_cast<int>(reader->lengthInSamples), 0, true, true))
            return Result<std::pair<std::unique_ptr<juce::AudioBuffer<float>>, SampleMetadata>>::fail("Read error");

        return Result<std::pair<std::unique_ptr<juce::AudioBuffer<float>>, SampleMetadata>>::success(
            std::make_pair(std::move(buffer), metadata)
        );
    }

private:
    std::vector<std::unique_ptr<FormatDecoder>> decoders;
};

} // namespace Aurora::Audio
