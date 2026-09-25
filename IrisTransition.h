#pragma once

// 環境のGLローダーに合わせて差し替えてください(GLAD想定)
#include <glad/glad.h>
#include <glm/glm.hpp>

// 画面を「四角形(矩形)」のアイリスでマスクするトランジション演出クラス
//
//   isOpening = true  : マスク全面(黒) → 画面全体が見える(アイリスアウト)
//   isOpening = false : 画面全体 → マスク全面(黒)(アイリスイン)
//
// 使い方:
//   IrisTransition iris;
//   iris.Start(false, 0.4f);      // 閉じる演出を開始
//   // 毎フレーム
//   iris.Update(deltaTime);
//   // シーンを描画し終えた後、最前面に呼ぶ
//   iris.Draw(screenWidth, screenHeight);
class IrisTransition
{
public:
    IrisTransition();
    ~IrisTransition();

    // GLリソースを保持するためコピー禁止
    IrisTransition(const IrisTransition&) = delete;
    IrisTransition& operator=(const IrisTransition&) = delete;

    // トランジション開始
    //   isOpening : true = アイリスアウト(黒→表示), false = アイリスイン(表示→黒)
    //   duration  : 秒数
    //   color     : マスクの色(デフォルト黒)
    void Start(bool isOpening, float duration, const glm::vec3& color = glm::vec3(0.0f, 0.0f, 0.0f));

    // 毎フレーム呼ぶ(deltaTime: 秒)
    void Update(float deltaTime);

    // シーン描画後、最前面に呼ぶ(2D後処理としてオーバーレイ描画する)
    void Draw(int screenWidth, int screenHeight);

    bool IsPlaying() const { return m_playing; }
    bool IsFullyClosed() const { return m_scale <= 0.0f; } // 画面が完全にマスクされているか

    void Stop();

private:
    void SetupQuad();
    unsigned int CompileShader(const char* vertSrc, const char* fragSrc);

    unsigned int m_VAO = 0;
    unsigned int m_VBO = 0;
    unsigned int m_shaderProgram = 0;

    bool  m_playing   = false;
    bool  m_isOpening = true;
    float m_elapsed   = 0.0f;
    float m_duration  = 1.0f;
    float m_scale     = 1.0f; // 0.0 = 完全にマスク, 1.0 = マスクなし(全画面表示)
    glm::vec3 m_maskColor{ 0.0f, 0.0f, 0.0f };
};