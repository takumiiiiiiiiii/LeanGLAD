#include "VideoTexture.h"
#include <iostream>

VideoTexture::~VideoTexture() {
    release();
}

VideoTexture::VideoTexture(VideoTexture&& other) noexcept {
    *this = std::move(other);
}

VideoTexture& VideoTexture::operator=(VideoTexture&& other) noexcept {
    if (this != &other) {
        release();

        cap_ = std::move(other.cap_);
        frame_ = std::move(other.frame_);
        textureID_ = other.textureID_;
        width_ = other.width_;
        height_ = other.height_;
        fps_ = other.fps_;
        frameInterval_ = other.frameInterval_;
        accumulatedTime_ = other.accumulatedTime_;
        looping_ = other.looping_;
        finished_ = other.finished_;
        loaded_ = other.loaded_;

        other.textureID_ = 0; // 相手側がGLリソースを破棄しないようにする
        other.loaded_ = false;
    }
    return *this;
}
//ファイルをロードし、テクスチャを生成する
bool VideoTexture::load(const std::string& path) {
    release(); // 既存のリソースがあれば先に解放

    cap_.open(path);
    if (!cap_.isOpened()) {
        std::cerr << "[VideoTexture] 動画を開けませんでした: " << path << std::endl;
        return false;
    }

    fps_ = cap_.get(cv::CAP_PROP_FPS);
    if (fps_ <= 0.0) fps_ = 30.0; // FPSが取得できない動画への保険
    frameInterval_ = 1.0 / fps_;
    accumulatedTime_ = 0.0;
    finished_ = false;

    if (!decodeNextFrame()) {
        std::cerr << "[VideoTexture] 最初のフレームを読み込めませんでした" << std::endl;
        return false;
    }

    width_ = frame_.cols;
    height_ = frame_.rows;

    allocateTexture();
    uploadFrame();

    loaded_ = true;
    return true;
}

bool VideoTexture::decodeNextFrame() {
    cap_ >> frame_;
    if (frame_.empty()) {
        if (looping_) {
            cap_.set(cv::CAP_PROP_POS_FRAMES, 0);
            cap_ >> frame_;
            if (frame_.empty()) return false; // それでも読めない場合は異常
        } else {
            finished_ = true;
            return false;
        }
    }
    applyFlip();
    return true;
}

void VideoTexture::applyFlip() {
    if (frame_.empty()) return;
    if (flipVertical_ && flipHorizontal_) {
        cv::flip(frame_, frame_, -1); // 上下左右両方
    } else if (flipVertical_) {
        cv::flip(frame_, frame_, 0);  // 上下(x軸中心)
    } else if (flipHorizontal_) {
        cv::flip(frame_, frame_, 1);  // 左右(y軸中心)
    }
}

void VideoTexture::allocateTexture() {
    glGenTextures(1, &textureID_);
    glBindTexture(GL_TEXTURE_2D, textureID_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // OpenCVの行データは4バイト境界に揃っていないことが多いため必須
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width_, height_, 0,
                 GL_BGR, GL_UNSIGNED_BYTE, nullptr);
}

void VideoTexture::uploadFrame() {
    if (frame_.empty()) return;
    glBindTexture(GL_TEXTURE_2D, textureID_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, width_, height_,
                     GL_BGR, GL_UNSIGNED_BYTE, frame_.data);
}

bool VideoTexture::update(double deltaTimeSeconds) {
    if (!loaded_ || finished_) return false;

    accumulatedTime_ += deltaTimeSeconds;

    bool updated = false;
    // deltaTimeがフレーム間隔より大きい場合に備えてwhileでフレームを追いつかせる
    while (accumulatedTime_ >= frameInterval_) {
        accumulatedTime_ -= frameInterval_;
        if (!decodeNextFrame()) {
            break; // finished_がtrueになっているはず(非ループ時)
        }
        updated = true;
    }

    if (updated) {
        uploadFrame();
    }
    return updated;
}

void VideoTexture::bind(GLuint unit) const {
    glActiveTexture(GL_TEXTURE0 + unit);
    glBindTexture(GL_TEXTURE_2D, textureID_);
}

void VideoTexture::release() {
    if (textureID_ != 0) {
        glDeleteTextures(1, &textureID_);
        textureID_ = 0;
    }
    if (cap_.isOpened()) {
        cap_.release();
    }
    loaded_ = false;
}