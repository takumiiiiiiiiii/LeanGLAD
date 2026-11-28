// #pragma once
// #include <glad/glad.h>
// #include <glm/glm.hpp>
// #include "../Entity/Object.h"
// #include "../Collision/CollisionMesh.h"
// #include "Cube.h"

// class CubeBehavior{
//     public:
//         // 仮想デストラクタを定義して、派生クラスのデストラクタが正しく呼び出されるようにする
//         virtual ~CubeBehavior() = default;
//         virtual void Update(Cube& cube, float deltaTime) = 0;
//         // virtual void OnCollision(Cube& cube, GameObject& other) = 0;
// }