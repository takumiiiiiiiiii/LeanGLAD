#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <map>
#include <string>
#include "Shader.h"
struct Character {
    unsigned int TextureID;  // テクスチャID
    glm::ivec2   Size;       // テキストサイズ
    glm::ivec2   Bearing;    // テキストのオフセット
    unsigned int Advance;    // 次のテキスト
};

class CharTexture{
    public:
        CharTexture();
        bool Init();
        void setPixcelSize(int pixcelSize);
        void RenderText(Shader &s, std::string text, float x, float y, float scale, glm::vec3 color);
    private:
        int pixcelSize;
        GLuint VAO;
        GLuint VBO;
        GLuint EBO;
        GLuint textureID = 0;
        std::map<char, Character> Characters;
};