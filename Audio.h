#pragma once

#if defined(LEANGLAD_OPENAL_SOFT) || !defined(__APPLE__)
#include <AL/al.h>
#include <AL/alc.h>
#else
#include <OpenAL/al.h>
#include <OpenAL/alc.h>
#endif

#include <string>
#include <vector>

class Audio
{
public:
    Audio() = default;
    ~Audio();

    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    bool Initialize();
    bool PlayWav(const std::string& path);
    void Shutdown();

private:
    struct Playback
    {
        ALuint source;
        ALuint buffer;
    };

    void ReleaseFinishedPlaybacks();

    ALCdevice* device = nullptr;
    ALCcontext* context = nullptr;
    std::vector<Playback> playbacks;
};
