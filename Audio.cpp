#include "Audio.h"

#include <algorithm>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <vector>

namespace
{
    std::uint16_t ReadU16(const std::vector<unsigned char>& bytes, std::size_t offset)
    {
        return static_cast<std::uint16_t>(bytes[offset]) |
            (static_cast<std::uint16_t>(bytes[offset + 1]) << 8);
    }

    std::uint32_t ReadU32(const std::vector<unsigned char>& bytes, std::size_t offset)
    {
        return static_cast<std::uint32_t>(bytes[offset]) |
            (static_cast<std::uint32_t>(bytes[offset + 1]) << 8) |
            (static_cast<std::uint32_t>(bytes[offset + 2]) << 16) |
            (static_cast<std::uint32_t>(bytes[offset + 3]) << 24);
    }

    bool Matches(const std::vector<unsigned char>& bytes, std::size_t offset, const char* text)
    {
        return bytes.size() >= offset + 4 &&
            bytes[offset] == static_cast<unsigned char>(text[0]) &&
            bytes[offset + 1] == static_cast<unsigned char>(text[1]) &&
            bytes[offset + 2] == static_cast<unsigned char>(text[2]) &&
            bytes[offset + 3] == static_cast<unsigned char>(text[3]);
    }
}

Audio::~Audio()
{
    Shutdown();
}

bool Audio::Initialize()
{
    if (device != nullptr && context != nullptr)
    {
        return true;
    }

    device = alcOpenDevice(nullptr);
    if (device == nullptr)
    {
        std::cerr << "Failed to open the default OpenAL device" << std::endl;
        return false;
    }

    context = alcCreateContext(device, nullptr);
    if (context == nullptr || alcMakeContextCurrent(context) == ALC_FALSE)
    {
        std::cerr << "Failed to create the OpenAL context" << std::endl;
        Shutdown();
        return false;
    }

    return true;
}

bool Audio::PlayWav(const std::string& path)
{
    if (context == nullptr || alcGetCurrentContext() != context)
    {
        std::cerr << "OpenAL is not initialized for this thread" << std::endl;
        return false;
    }

    std::ifstream input(path, std::ios::binary);
    if (!input)
    {
        std::cerr << "Failed to open WAV file: " << path << std::endl;
        return false;
    }

    const std::istreambuf_iterator<char> inputBegin(input);
    const std::istreambuf_iterator<char> inputEnd;
    const std::vector<unsigned char> bytes(inputBegin, inputEnd);
    if (!Matches(bytes, 0, "RIFF") || !Matches(bytes, 8, "WAVE"))
    {
        std::cerr << "Invalid WAV file: " << path << std::endl;
        return false;
    }

    std::uint16_t audioFormat = 0;
    std::uint16_t channels = 0;
    std::uint16_t bitsPerSample = 0;
    std::uint32_t sampleRate = 0;
    std::size_t dataOffset = 0;
    std::size_t dataSize = 0;
    bool foundFormat = false;
    bool foundData = false;

    for (std::size_t offset = 12; offset + 8 <= bytes.size();)
    {
        const std::uint32_t chunkSize = ReadU32(bytes, offset + 4);
        const std::size_t chunkData = offset + 8;
        if (chunkSize > bytes.size() - chunkData)
        {
            std::cerr << "Truncated WAV chunk: " << path << std::endl;
            return false;
        }

        if (Matches(bytes, offset, "fmt "))
        {
            if (chunkSize < 16)
            {
                std::cerr << "Invalid WAV format chunk: " << path << std::endl;
                return false;
            }
            audioFormat = ReadU16(bytes, chunkData);
            channels = ReadU16(bytes, chunkData + 2);
            sampleRate = ReadU32(bytes, chunkData + 4);
            bitsPerSample = ReadU16(bytes, chunkData + 14);
            foundFormat = true;
        }
        else if (Matches(bytes, offset, "data"))
        {
            dataOffset = chunkData;
            dataSize = chunkSize;
            foundData = true;
        }

        const std::size_t paddedSize = static_cast<std::size_t>(chunkSize) + (chunkSize & 1u);
        if (paddedSize > bytes.size() - chunkData)
        {
            break;
        }
        offset = chunkData + paddedSize;
    }

    if (!foundFormat || !foundData || audioFormat != 1 || sampleRate == 0 ||
        dataSize == 0 || dataSize > static_cast<std::size_t>(std::numeric_limits<ALsizei>::max()))
    {
        std::cerr << "Unsupported or invalid PCM WAV file: " << path << std::endl;
        return false;
    }

    ALenum format = 0;
    if (channels == 1 && bitsPerSample == 8)
    {
        format = AL_FORMAT_MONO8;
    }
    else if (channels == 1 && bitsPerSample == 16)
    {
        format = AL_FORMAT_MONO16;
    }
    else if (channels == 2 && bitsPerSample == 8)
    {
        format = AL_FORMAT_STEREO8;
    }
    else if (channels == 2 && bitsPerSample == 16)
    {
        format = AL_FORMAT_STEREO16;
    }
    else
    {
        std::cerr << "Unsupported WAV channel count or bit depth: " << path << std::endl;
        return false;
    }

    ReleaseFinishedPlaybacks();
    while (alGetError() != AL_NO_ERROR) {}

    ALuint buffer = 0;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, format, bytes.data() + dataOffset,
        static_cast<ALsizei>(dataSize), static_cast<ALsizei>(sampleRate));
    if (alGetError() != AL_NO_ERROR)
    {
        if (buffer != 0)
        {
            alDeleteBuffers(1, &buffer);
        }
        std::cerr << "Failed to create OpenAL audio buffer for: " << path << std::endl;
        return false;
    }

    ALuint source = 0;
    alGenSources(1, &source);
    if (alGetError() != AL_NO_ERROR)
    {
        alDeleteBuffers(1, &buffer);
        std::cerr << "Failed to create OpenAL audio source" << std::endl;
        return false;
    }

    alSourcei(source, AL_BUFFER, static_cast<ALint>(buffer));
    alSourcePlay(source);
    if (alGetError() != AL_NO_ERROR)
    {
        alDeleteSources(1, &source);
        alDeleteBuffers(1, &buffer);
        std::cerr << "Failed to start WAV playback: " << path << std::endl;
        return false;
    }

    playbacks.push_back({source, buffer});
    return true;
}

void Audio::ReleaseFinishedPlaybacks()
{
    auto playback = playbacks.begin();
    while (playback != playbacks.end())
    {
        ALint state = AL_STOPPED;
        alGetSourcei(playback->source, AL_SOURCE_STATE, &state);
        if (state == AL_STOPPED)
        {
            alDeleteSources(1, &playback->source);
            alDeleteBuffers(1, &playback->buffer);
            playback = playbacks.erase(playback);
        }
        else
        {
            ++playback;
        }
    }
}

void Audio::Shutdown()
{
    if (context != nullptr)
    {
        if (alcGetCurrentContext() == context)
        {
            alcMakeContextCurrent(nullptr);
        }

        for (const Playback& playback : playbacks)
        {
            alSourceStop(playback.source);
            alDeleteSources(1, &playback.source);
            alDeleteBuffers(1, &playback.buffer);
        }
        playbacks.clear();

        alcDestroyContext(context);
        context = nullptr;
    }

    if (device != nullptr)
    {
        alcCloseDevice(device);
        device = nullptr;
    }
}
