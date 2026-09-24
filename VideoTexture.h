#pragma once

#include <glad/glad.h>
#include <opencv2/opencv.hpp>
#include <string>

// OpenCVで動画を読み込み、OpenGLテクスチャとして提供するクラス。
// - update() を毎フレーム呼ぶと、動画のFPSに合わせて内部で自動的に
//   次のフレームに進み、テクスチャを更新する。
// - ループ再生させるかどうかは setLooping() で切り替え可能。
// - bind(unit) でシェーダー側のサンプラーユニットにバインドする。
class VideoTexture {
public:
    VideoTexture() = default;
    ~VideoTexture();

    // コピー禁止(GLリソース/VideoCaptureを持つため)。必要ならムーブは許可。
    VideoTexture(const VideoTexture&) = delete;
    VideoTexture& operator=(const VideoTexture&) = delete;
    VideoTexture(VideoTexture&& other) noexcept;
    VideoTexture& operator=(VideoTexture&& other) noexcept;

    // 動画ファイルを開き、テクスチャを確保する。成功したらtrue。
    bool load(const std::string& path);

    // 経過時間(秒)を渡して呼ぶ。動画のFPS間隔を超えていれば次のフレームを
    // 読み込みテクスチャを更新する。更新した場合はtrueを返す。
    bool update(double deltaTimeSeconds);

    // 指定したテクスチャユニット(0, 1, ...)にバインドする。
    void bind(GLuint unit = 0) const;

    // 動画終端に達したらループ再生するかどうか(デフォルトtrue)。
    void setLooping(bool loop) { looping_ = loop; }
    bool isLooping() const { return looping_; }

    // 上下反転。OpenCVの画像は上が原点、OpenGLのテクスチャ座標は下が原点なので
    // そのままだと映像が上下逆に表示されることが多く、その調整に使う。
    void setFlipVertical(bool flip) { flipVertical_ = flip; }
    bool isFlipVertical() const { return flipVertical_; }

    // 左右反転(ミラー表示など)。
    void setFlipHorizontal(bool flip) { flipHorizontal_ = flip; }
    bool isFlipHorizontal() const { return flipHorizontal_; }

    // 動画終端に達し、かつループしない設定の場合にtrueを返す。
    bool isFinished() const { return finished_; }

    int width() const { return width_; }
    int height() const { return height_; }
    GLuint textureID() const { return textureID_; }

    // 明示的に解放したい場合。デストラクタでも自動的に呼ばれる。
    void release();

private:
    bool decodeNextFrame();      // cap_から次のフレームを読み、frame_に格納
    void applyFlip();            // flipVertical_/flipHorizontal_設定に応じてframe_を反転
    void uploadFrame();          // frame_の内容をGPUテクスチャに転送(glTexSubImage2D)
    void allocateTexture();      // 初回のみ glTexImage2D でテクスチャ領域を確保

    cv::VideoCapture cap_;
    cv::Mat frame_;

    GLuint textureID_ = 0;
    int width_ = 0;
    int height_ = 0;

    double fps_ = 30.0;
    double frameInterval_ = 1.0 / 30.0;
    double accumulatedTime_ = 0.0;

    bool looping_ = true;
    bool finished_ = false;
    bool loaded_ = false;

    bool flipVertical_ = false;
    bool flipHorizontal_ = false;
};