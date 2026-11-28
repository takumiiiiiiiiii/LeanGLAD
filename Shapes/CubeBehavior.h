#pragma once
#include <glad/glad.h>
#include <glm/glm.hpp>
#include "../Entity/Object.h"
#include "../Collision/CollisionMesh.h"
class Cube;
class GameObject;
class CubeBehavior{
    public:
        // 仮想デストラクタを定義して、派生クラスのデストラクタが正しく呼び出されるようにする
        virtual ~CubeBehavior() = default;
        //Behavior設定時に呼び出す
        virtual void OnAttach(Cube& cube) {};
        virtual void Update(Cube& cube, float deltaTime) = 0;
        
        // virtual void OnCollision(Cube& cube, GameObject& other) = 0;
};