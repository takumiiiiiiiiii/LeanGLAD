#pragma once

#include <iostream>
#include <string>
#include <vector>

#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "Mesh.h"
#include "Shader.h"

unsigned int TextureFromFile(const char *path, const std::string &directory, bool gamma = false);

class Model
{
public:
    std::vector<TextureMesh> textures_loaded;
    std::vector<Mesh> meshes;
    std::string directory;
    bool gammaCorrection;

    Model(std::string const &path, bool gamma = false);
    void Draw(Shader &shader);

private:
    void loadModel(std::string const &path);
    void processNode(aiNode *node, const aiScene *scene,const aiMatrix4x4& parentTransform);
    Mesh processMesh(aiMesh *mesh, const aiScene *scene,const aiMatrix4x4& transform);
    std::vector<TextureMesh> loadMaterialTextures(aiMaterial *mat, aiTextureType type, std::string typeName);
};