#pragma once
// OpenAL でBGM(ループ再生)と効果音(同時発音)を扱うクラス
// 対応フォーマット: PCM WAV (8/16bit, モノラル/ステレオ)
// リンク: Linux/macOS: -lopenal (macOSは -framework OpenAL) / Windows: OpenAL32.lib (OpenAL Soft推奨)

#include <AL/al.h>
#include <AL/alc.h>

#include <cstdint>
#include <cstring>
#include <fstream>
#include <stdexcept>
#include <string>
#include <unordered_map>
#include <vector>

class AudioManager {
public:
    explicit AudioManager(int sePoolSize = 16);
    ~AudioManager();

    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // ---------- 効果音 ----------
    // name で登録しておき、playSE(name) で鳴らす
    void loadSE(const std::string& name, const std::string& path);
    void playSE(const std::string& name, float volume = 1.0f, float pitch = 1.0f);

    // ---------- BGM ----------
    void playBGM(const std::string& path, bool loop = true);

    void pauseBGM();
    void resumeBGM();
    void stopBGM();

    void setBGMVolume(float v);

    // 全体音量 (BGM・SE共通)
    void setMasterVolume(float v);

private:
    ALint bgmState() const;

    // 再生中でないソースを返す。全部使用中なら先頭を奪う
    ALuint acquireSESource();

    template <typename T>
    static T readValue(std::ifstream& f);

    // WAVを読み込んでOpenALバッファを作る
    static ALuint createBufferFromWav(const std::string& path);

    ALCdevice*  device_  = nullptr;
    ALCcontext* context_ = nullptr;

    std::unordered_map<std::string, ALuint> seBuffers_;
    std::vector<ALuint> seSources_;

    ALuint bgmSource_ = 0;
    ALuint bgmBuffer_ = 0;
    float  bgmVolume_ = 1.0f;
};
