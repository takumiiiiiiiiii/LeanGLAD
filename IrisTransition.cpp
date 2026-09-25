#include "IrisTransition.h"
#include <algorithm>
#include <iostream>

namespace
{
    const char* kVertexShaderSrc = R"(
#version 330 core
layout (location = 0) in vec2 aPos;

void main()
{
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

    // gl_FragCoord (ピクセル座標)を直接使うことで、アスペクト比を気にせず
    // 中心から四角形(矩形)に広がる/縮むマスクを描く
    const char* kFragmentShaderSrc = R"(
#version 330 core
out vec4 FragColor;

uniform vec2  u_resolution;
uniform float u_scale;   // 0.0 = 全面マスク, 1.0 = マスクなし
uniform vec3  u_color;

void main()
{
    vec2 center   = u_resolution * 0.5;
    vec2 halfSize = center * u_scale;      // 矩形(アイリス)の半径
    vec2 diff     = abs(gl_FragCoord.xy - center);

    if (diff.x > halfSize.x || diff.y > halfSize.y)
    {
        FragColor = vec4(u_color, 1.0);
    }
    else
    {
        discard; // アイリスの内側は下のシーンをそのまま見せる
    }
}
)";
}

IrisTransition::IrisTransition()
{
    m_shaderProgram = CompileShader(kVertexShaderSrc, kFragmentShaderSrc);
    SetupQuad();
}

IrisTransition::~IrisTransition()
{
    if (m_VAO) glDeleteVertexArrays(1, &m_VAO);
    if (m_VBO) glDeleteBuffers(1, &m_VBO);
    if (m_shaderProgram) glDeleteProgram(m_shaderProgram);
}

void IrisTransition::SetupQuad()
{
    // NDC空間全面を覆う三角形2枚(6頂点)
    float vertices[] = {
        -1.0f, -1.0f,
         1.0f, -1.0f,
         1.0f,  1.0f,

        -1.0f, -1.0f,
         1.0f,  1.0f,
        -1.0f,  1.0f,
    };

    glGenVertexArrays(1, &m_VAO);
    glGenBuffers(1, &m_VBO);

    glBindVertexArray(m_VAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    glBindVertexArray(0);
}

unsigned int IrisTransition::CompileShader(const char* vertSrc, const char* fragSrc)
{
    auto compile = [](GLenum type, const char* src) -> unsigned int
    {
        unsigned int shader = glCreateShader(type);
        glShaderSource(shader, 1, &src, nullptr);
        glCompileShader(shader);

        int success = 0;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            char log[512];
            glGetShaderInfoLog(shader, 512, nullptr, log);
            std::cerr << "[IrisTransition] シェーダーコンパイルエラー:\n" << log << std::endl;
        }
        return shader;
    };

    unsigned int vert = compile(GL_VERTEX_SHADER, vertSrc);
    unsigned int frag = compile(GL_FRAGMENT_SHADER, fragSrc);

    unsigned int program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    int success = 0;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        char log[512];
        glGetProgramInfoLog(program, 512, nullptr, log);
        std::cerr << "[IrisTransition] シェーダーリンクエラー:\n" << log << std::endl;
    }

    glDeleteShader(vert);
    glDeleteShader(frag);

    return program;
}

void IrisTransition::Start(bool isOpening, float duration, const glm::vec3& color)
{
    //アニメ再生を明示的にストップするまでStartで再びストップはできない
    if (m_playing)
    {
        return;
    }
    m_isOpening = isOpening;
    m_duration  = std::max(duration, 0.0001f);
    m_maskColor = color;
    m_elapsed   = 0.0f;
    m_playing   = true;
    m_scale     = isOpening ? 0.0f : 1.0f; // 開始直後の1フレーム目のちらつきを防ぐ
}

void IrisTransition::Update(float deltaTime)
{
    if (!m_playing) return;

    m_elapsed += deltaTime;
    float t = std::min(m_elapsed / m_duration, 1.0f);

    m_scale = m_isOpening ? t : (1.0f - t);

    if (t >= 1.0f)
    {
        m_playing = false;
    }
}

void IrisTransition::Draw(int screenWidth, int screenHeight)
{
    if (m_scale >= 1.0f) return; // 完全に開いている場合は描画不要

    GLboolean depthWasEnabled = GL_FALSE;
    glGetBooleanv(GL_DEPTH_TEST, &depthWasEnabled);
    glDisable(GL_DEPTH_TEST);

    glUseProgram(m_shaderProgram);
    glUniform2f(glGetUniformLocation(m_shaderProgram, "u_resolution"),
                static_cast<float>(screenWidth), static_cast<float>(screenHeight));
    glUniform1f(glGetUniformLocation(m_shaderProgram, "u_scale"), m_scale);
    glUniform3fv(glGetUniformLocation(m_shaderProgram, "u_color"), 1, &m_maskColor[0]);

    glBindVertexArray(m_VAO);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);

    if (depthWasEnabled) glEnable(GL_DEPTH_TEST);
}

void IrisTransition::Stop()
{
    m_playing = false;
}