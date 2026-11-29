#pragma once

#include <vector>
#include <memory>

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>

#include "Cube.h"

class Shader;

class CubeGroup : public Object
{
public:
    CubeGroup() = default;
    ~CubeGroup() = default;

    // コピー禁止
    CubeGroup(const CubeGroup&) = delete;
    CubeGroup& operator=(const CubeGroup&) = delete;

    // Cube追加
    Cube& AddCube(
        std::unique_ptr<Cube> cube,
        glm::ivec3 gridPosition
    );

    // Cube削除
    void RemoveCube(uint32_t cubeId);

    // 更新・描画
    void Update(float deltaTime) override;
    void Draw(Shader& shader) override;

    // グループTransform
    void SetPosition(glm::vec3 position);
    void SetRotation(glm::quat rotation);
    void SetScale(glm::vec3 scale);
    
    // コリジョンメッシュに登録
    void registerCollision(CollisionMesh& collision);
private:
    struct CubePart
    {
        std::unique_ptr<Cube> cube;

        // CubeGroup内のグリッド座標
        glm::ivec3 gridPosition;

        // AddCube時のCubeのローカル拡縮
        glm::vec3 localScale{ 1.0f };
    };

    std::vector<CubePart> cubes;

    // グループ内のCubeの隣接関係を再計算
    void UpdateAdjacency();

    // グループ全体のModel Matrix
    glm::mat4 GetModelMatrix() const;
};