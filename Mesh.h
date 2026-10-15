#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glad/glad.h> 
#include <vector>
#include <string>
#include "Shader.h"
struct Vertex{
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};
struct TextureMesh {
    unsigned int id;
    std::string type;
};  

class Mesh{
    public:
        Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<TextureMesh> textures);
        void Draw(Shader &shader);
        //mesh data
        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<TextureMesh> textures;
    private:
        //レンダリングデータ
        unsigned int VAO,VBO,EBO;

        void setupMesh();
};
