#include "Sprite2D.h"
#include "../Shader.h"

Sprite2D::Sprite2D(GLuint textureID, int texW, int texH)
    : textureID(textureID),
      imageAspect(static_cast<float>(texW) / static_cast<float>(texH))
{
    Init();
}

Sprite2D::~Sprite2D()
{
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
}

void Sprite2D::Init()
{
    // Position(x,y,z)   TexCoord(u,v)   ※Cubeの Front 面と同じUVの向き
    const float vertices[] = {
        -0.5f, -0.5f, 0.0f,  0.0f, 0.0f,
         0.5f, -0.5f, 0.0f,  1.0f, 0.0f,
         0.5f,  0.5f, 0.0f,  1.0f, 1.0f,

         0.5f,  0.5f, 0.0f,  1.0f, 1.0f,
        -0.5f,  0.5f, 0.0f,  0.0f, 1.0f,
        -0.5f, -0.5f, 0.0f,  0.0f, 0.0f,
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // location 0: Position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // location 2: TexCoord(シェーダーの layout に合わせる。location 1 の法線は使わない)
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Sprite2D::SetPosition(const glm::vec2& ndcPos)
{
    transform.SetPosition(glm::vec3(ndcPos, 0.0f));
}

void Sprite2D::SetSize(const glm::vec2& ndcSize)
{
    transform.SetScale(glm::vec3(ndcSize, 1.0f));
}

void Sprite2D::SetHeightKeepAspect(float ndcHeight, float windowAspect)
{
    // NDC は画面の幅も高さも -1〜1 (=2) に正規化されているので、
    // ウィンドウ比 (幅/高さ) で割らないと画像が横に伸びる
    float ndcWidth = ndcHeight * imageAspect / windowAspect;
    SetSize({ ndcWidth, ndcHeight });
}

void Sprite2D::Draw(Shader& shader)
{
    // UI 用の描画状態(元の状態を保存して最後に戻す)
    GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    shader.setMat4("model", transform.GetModelMatrix());

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);

    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    if (depthWasEnabled) glEnable(GL_DEPTH_TEST);
    if (!blendWasEnabled) glDisable(GL_BLEND);
}