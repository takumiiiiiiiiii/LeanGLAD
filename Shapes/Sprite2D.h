#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "../Entity/Transform.h"   // Cube.h が使っているものと同じ Transform クラス

class Shader;

class Sprite2D
{
public:
    // texW, texH: テクスチャのピクセルサイズ(アスペクト比の計算に使う)
    Sprite2D(GLuint textureID, int texW, int texH);
    ~Sprite2D();

    // VAO/VBO を持つのでコピー禁止
    Sprite2D(const Sprite2D&) = delete;
    Sprite2D& operator=(const Sprite2D&) = delete;

    void Draw(Shader& shader);

    // 位置は NDC 座標 (-1〜1)。中心が基準
    void SetPosition(const glm::vec2& ndcPos);

    // 高さ(NDC単位)を指定し、画像とウィンドウの比率から幅を自動計算
    void SetHeightKeepAspect(float ndcHeight, float windowAspect);

    // 幅・高さを直接指定(NDC単位)
    void SetSize(const glm::vec2& ndcSize);

    void SetTexture(GLuint textureID) { this->textureID = textureID; }

private:
    void Init();

    GLuint VAO = 0, VBO = 0;
    GLuint textureID = 0;
    float imageAspect = 1.0f;   // 画像の 幅 / 高さ
    Transform transform;
};