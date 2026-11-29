#include "Cube.h"
#include "../Shader.h"
#include "../Shapes/DefaultCubeBehavior.h"
// 静的メンバ初期化
uint32_t Cube::nextCubeId = 1;

Cube::Cube(float input_size, GLuint textureID)
        : cubeId(nextCubeId++),
            textureID(textureID)
{
    CubeInit(input_size);
    // デフォルトのBehaviorを設定
    SetBehavior(
        std::make_unique<DefaultCubeBehavior>()
    );
}

Cube::~Cube()
{
    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
}

// Behaviorの更新
void Cube::Update(float deltaTime)
{
    if (behavior)
        behavior->Update(*this, deltaTime);
}

void Cube::Draw(Shader& shader)
{
    
    shader.setMat4("model", transform.GetModelMatrix());
    if (textureID != 0) {
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureID);
    }
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
    
}

void Cube::SetTexture(GLuint textureID)
{
    this->textureID = textureID;
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
}

void Cube::CubeInit(float input_size){
     this->size = input_size;
    float s = size * 0.5f;

    // Position(x,y,z)      Normal(x,y,z)      TexCoord(u,v)
    float vertices[] = {
        // Position(x,y,z)      Normal(x,y,z)      TexCoord(u,v)
        // Front (-Z)
        -s, -s, -s,  0.0f, 0.0f,-1.0f, 0.0f,0.0f,
        s, -s, -s,  0.0f, 0.0f,-1.0f, 1.0f,0.0f,
        s,  s, -s,  0.0f, 0.0f,-1.0f, 1.0f,1.0f,
        s,  s, -s,  0.0f, 0.0f,-1.0f, 1.0f,1.0f,
        -s,  s, -s,  0.0f, 0.0f,-1.0f, 0.0f,1.0f,
        -s, -s, -s,  0.0f, 0.0f,-1.0f, 0.0f,0.0f,
        // Back (+Z)
        -s, -s,  s,  0.0f, 0.0f, 1.0f, 0.0f,0.0f,
        s, -s,  s,  0.0f, 0.0f, 1.0f, 1.0f,0.0f,
        s,  s,  s,  0.0f, 0.0f, 1.0f, 1.0f,1.0f,
        s,  s,  s,  0.0f, 0.0f, 1.0f, 1.0f,1.0f,
        -s,  s,  s,  0.0f, 0.0f, 1.0f, 0.0f,1.0f,
        -s, -s,  s,  0.0f, 0.0f, 1.0f, 0.0f,0.0f,
        // Left (-X)
        -s,  s,  s, -1.0f, 0.0f, 0.0f, 1.0f,0.0f,
        -s,  s, -s, -1.0f, 0.0f, 0.0f, 1.0f,1.0f,
        -s, -s, -s, -1.0f, 0.0f, 0.0f, 0.0f,1.0f,
        -s, -s, -s, -1.0f, 0.0f, 0.0f, 0.0f,1.0f,
        -s, -s,  s, -1.0f, 0.0f, 0.0f, 0.0f,0.0f,
        -s,  s,  s, -1.0f, 0.0f, 0.0f, 1.0f,0.0f,
        // Right (+X)
        s,  s,  s,  1.0f, 0.0f, 0.0f, 1.0f,0.0f,
        s,  s, -s,  1.0f, 0.0f, 0.0f, 1.0f,1.0f,
        s, -s, -s,  1.0f, 0.0f, 0.0f, 0.0f,1.0f,
        s, -s, -s,  1.0f, 0.0f, 0.0f, 0.0f,1.0f,
        s, -s,  s,  1.0f, 0.0f, 0.0f, 0.0f,0.0f,
        s,  s,  s,  1.0f, 0.0f, 0.0f, 1.0f,0.0f,
        // Bottom (-Y)
        -s, -s, -s,  0.0f,-1.0f, 0.0f, 0.0f,1.0f,
        s, -s, -s,  0.0f,-1.0f, 0.0f, 1.0f,1.0f,
        s, -s,  s,  0.0f,-1.0f, 0.0f, 1.0f,0.0f,
        s, -s,  s,  0.0f,-1.0f, 0.0f, 1.0f,0.0f,
        -s, -s,  s,  0.0f,-1.0f, 0.0f, 0.0f,0.0f,
        -s, -s, -s,  0.0f,-1.0f, 0.0f, 0.0f,1.0f,
        // Top (+Y)
        -s,  s, -s,  0.0f, 1.0f, 0.0f, 0.0f,1.0f,
        s,  s, -s,  0.0f, 1.0f, 0.0f, 1.0f,1.0f,
        s,  s,  s,  0.0f, 1.0f, 0.0f, 1.0f,0.0f,
        s,  s,  s,  0.0f, 1.0f, 0.0f, 1.0f,0.0f,
        -s,  s,  s,  0.0f, 1.0f, 0.0f, 0.0f,0.0f,
        -s,  s, -s,  0.0f, 1.0f, 0.0f, 0.0f,1.0f,
    };

    // 衝突判定用にpositionだけ抜き出して保持(描画用配列とは別物)
    localPositions.reserve(sizeof(vertices) / (8 * sizeof(float)));
    for (size_t i = 0; i < sizeof(vertices) / sizeof(float); i += 8) {
        localPositions.emplace_back(vertices[i], vertices[i + 1], vertices[i + 2]);
    }
    // 衝突判定用にpositionだけ抜き出して保持(描画用配列とは別物)
    normals.reserve(sizeof(vertices) / (8 * sizeof(float)));
    for (size_t i = 0; i < sizeof(vertices) / sizeof(float); i += 8) {
        normals.emplace_back(vertices[i+3], vertices[i + 4], vertices[i + 5]);
    }
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER,
                 sizeof(vertices),
                 vertices,
                 GL_STATIC_DRAW);


    // Position
    glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8 * sizeof(float),(void*)0);
    glEnableVertexAttribArray(0);

    // Normal
    glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8 * sizeof(float),(void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Texture
    glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8 * sizeof(float),(void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);
}

void Cube::SetTransformPosition(glm::vec3 position){
    this->transform.SetPosition(position);
}
void Cube::SetScale(glm::vec3 scale) {
    this->transform.SetScale(scale);
}
glm::vec3 Cube::GetScale(){
    return transform.GetScale();
}
// Behaviorの設定
void Cube::SetBehavior(std::unique_ptr<CubeBehavior> newBehavior)
{
    behavior = std::move(newBehavior);
    if (behavior)
    {
        behavior->OnAttach(*this);
    }
}

void Cube::RegisterCollision(CollisionMesh& collision) const
{
    glm::mat4 model = transform.GetModelMatrix();

    // ローカル座標をワールド座標へ変換
    std::vector<glm::vec3> worldPositions;
    worldPositions.reserve(localPositions.size());
    for (const auto& p : localPositions) {
        worldPositions.push_back(glm::vec3(model * glm::vec4(p, 1.0f)));
    }

    // // indicesを3つずつ読んで三角形として登録
    for (size_t i = 0; i + 2 < localPositions.size(); i += 3) {
        collision.addTriangle(
            worldPositions[i],
            worldPositions[i+1],
            worldPositions[i+2],
            normals[i]
        );
    }
}
// CollisionMeshに三角形を登録し、Cube IDを付与する
void Cube::RegisterCollisionAndStoreIndices(CollisionMesh& collision)
{
    glm::mat4 model = transform.GetModelMatrix();

    // ローカル座標をワールド座標へ変換
    std::vector<glm::vec3> worldPositions;
    worldPositions.reserve(localPositions.size());
    for (const auto& p : localPositions) {
        worldPositions.push_back(glm::vec3(model * glm::vec4(p, 1.0f)));
    }
    std::cout << transform.GetPosition().x ;
    std::cout << transform.GetPosition().y ;
    std::cout << transform.GetPosition().z << std::endl;
    // indicesを3つずつ読んで三角形として登録し、Cube IDを付与
    for (size_t i = 0; i + 2 < localPositions.size(); i += 3) {

        collision.addTriangleWithCubeId(
            worldPositions[i],
            worldPositions[i+1],
            worldPositions[i+2],
            normals[i],
            cubeId  // このCubeの一意なID
        );
    }
}

