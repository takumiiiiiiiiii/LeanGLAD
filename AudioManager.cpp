#include "AudioManager.h"

AudioManager::AudioManager(int sePoolSize) {
    // 初期化
    device_ = alcOpenDevice(nullptr);
    if (!device_) throw std::runtime_error("OpenAL: デバイスを開けません");
    context_ = alcCreateContext(device_, nullptr);
    if (!context_ || !alcMakeContextCurrent(context_))
        throw std::runtime_error("OpenAL: コンテキスト作成に失敗");

    // 効果音用ソースのプール
    seSources_.resize(sePoolSize);
    alGenSources(static_cast<ALsizei>(sePoolSize), seSources_.data());
    // BGM用ソース
    alGenSources(1, &bgmSource_);
}

AudioManager::~AudioManager() {
    alSourceStop(bgmSource_);
    alDeleteSources(1, &bgmSource_);
    for (ALuint s : seSources_) alSourceStop(s);
    alDeleteSources(static_cast<ALsizei>(seSources_.size()), seSources_.data());
    for (auto& kv : seBuffers_) alDeleteBuffers(1, &kv.second);
    if (bgmBuffer_) alDeleteBuffers(1, &bgmBuffer_);

    alcMakeContextCurrent(nullptr);
    alcDestroyContext(context_);
    alcCloseDevice(device_);
}

ALint AudioManager::bgmState() const {
    ALint s = 0;
    alGetSourcei(bgmSource_, AL_SOURCE_STATE, &s);
    return s;
}

ALuint AudioManager::acquireSESource() {
    for (ALuint s : seSources_) {
        ALint state = 0;
        alGetSourcei(s, AL_SOURCE_STATE, &state);
        if (state != AL_PLAYING) return s;
    }
    return seSources_.front();
}

template <typename T>
T AudioManager::readValue(std::ifstream& f) {
    T v{};
    f.read(reinterpret_cast<char*>(&v), sizeof(T));
    return v;
}

ALuint AudioManager::createBufferFromWav(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) throw std::runtime_error("WAVを開けません: " + path);

    char id[4];
    f.read(id, 4);
    if (std::memcmp(id, "RIFF", 4) != 0) throw std::runtime_error("RIFFではありません: " + path);
    AudioManager::readValue<uint32_t>(f);
    f.read(id, 4);
    if (std::memcmp(id, "WAVE", 4) != 0) throw std::runtime_error("WAVEではありません: " + path);

    uint16_t channels = 0, bits = 0, format = 0;
    uint32_t sampleRate = 0;
    std::vector<char> data;

    while (f.read(id, 4)) {
        uint32_t size = AudioManager::readValue<uint32_t>(f);
        if (std::memcmp(id, "fmt ", 4) == 0) {
            format = AudioManager::readValue<uint16_t>(f);
            channels = AudioManager::readValue<uint16_t>(f);
            sampleRate = AudioManager::readValue<uint32_t>(f);
            AudioManager::readValue<uint32_t>(f);
            AudioManager::readValue<uint16_t>(f);
            bits = AudioManager::readValue<uint16_t>(f);
            if (size > 16) f.seekg(size - 16, std::ios::cur);
        } else if (std::memcmp(id, "data", 4) == 0) {
            data.resize(size);
            f.read(data.data(), size);
            break;
        } else {
            f.seekg(size + (size & 1), std::ios::cur);
        }
    }

    if (format != 1) throw std::runtime_error("非圧縮PCMのWAVのみ対応: " + path);
    if (data.empty()) throw std::runtime_error("dataチャンクがありません: " + path);

    ALenum alFormat;
    if (channels == 1 && bits == 8) alFormat = AL_FORMAT_MONO8;
    else if (channels == 1 && bits == 16) alFormat = AL_FORMAT_MONO16;
    else if (channels == 2 && bits == 8) alFormat = AL_FORMAT_STEREO8;
    else if (channels == 2 && bits == 16) alFormat = AL_FORMAT_STEREO16;
    else throw std::runtime_error("未対応のフォーマット: " + path);

    ALuint buffer = 0;
    alGenBuffers(1, &buffer);
    alBufferData(buffer, alFormat, data.data(),
                 static_cast<ALsizei>(data.size()),
                 static_cast<ALsizei>(sampleRate));
    return buffer;
}

void AudioManager::pauseBGM() {
    alSourcePause(bgmSource_);
}

void AudioManager::resumeBGM() {
    if (bgmState() == AL_PAUSED) alSourcePlay(bgmSource_);
}

void AudioManager::stopBGM() {
    alSourceStop(bgmSource_);
}

void AudioManager::setBGMVolume(float v) {
    bgmVolume_ = v;
    alSourcef(bgmSource_, AL_GAIN, v);
}

void AudioManager::setMasterVolume(float v) {
    alListenerf(AL_GAIN, v);
}

void AudioManager::loadSE(const std::string& name, const std::string& path) {
    if (seBuffers_.count(name)) return;
    seBuffers_[name] = createBufferFromWav(path);
}

void AudioManager::playSE(const std::string& name, float volume, float pitch) {
    auto it = seBuffers_.find(name);
    if (it == seBuffers_.end()) return;

    ALuint src = acquireSESource();
    alSourceStop(src);
    alSourcei(src, AL_BUFFER, static_cast<ALint>(it->second));
    alSourcef(src, AL_GAIN, volume);
    alSourcef(src, AL_PITCH, pitch);
    alSourcei(src, AL_LOOPING, AL_FALSE);
    alSourcePlay(src);
}

void AudioManager::playBGM(const std::string& path, bool loop) {
    alSourceStop(bgmSource_);
    alSourcei(bgmSource_, AL_BUFFER, 0);
    if (bgmBuffer_) alDeleteBuffers(1, &bgmBuffer_);

    bgmBuffer_ = createBufferFromWav(path);
    alSourcei(bgmSource_, AL_BUFFER, static_cast<ALint>(bgmBuffer_));
    alSourcei(bgmSource_, AL_LOOPING, loop ? AL_TRUE : AL_FALSE);
    alSourcef(bgmSource_, AL_GAIN, bgmVolume_);
    alSourcePlay(bgmSource_);
}


