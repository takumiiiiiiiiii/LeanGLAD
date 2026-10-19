#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Object.h"
#include "../Collision/CollisionMesh.h"
#include "../Shapes/Cube.h"
#include "../Core/Input.h"
#include "../Camera.h"
#include "../Phythiks/Kinematics.h"
#include "../Collision/AABB.h"
#include "../Model.h"

class ModelObject : public Object
{
public:

    explicit ModelObject(std::string const &modelPath);
    void Draw(Shader& shader) override;

    //ゲッター・セッター
    glm::vec3 GetPosition() const;
    void SetPosition(const glm::vec3& pos);
    void SetScale(glm::vec3 scale);
private:
    Model model;
};
