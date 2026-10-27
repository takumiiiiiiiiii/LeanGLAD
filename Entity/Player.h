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
#include "ModelObject.h"

class BlockWorld;
//Shaderクラスの前方宣言
constexpr float G = 9.81;
constexpr float kPlayerNormalSizeReduction = 0.2f;
class Shader;
class BlockWorld;
struct GroundHitInfo
{
    bool grounded = false;
    glm::vec3 point{0.0f};   // 接地点のワールド座標
    glm::vec3 normal{0.0f};  // 地面の法線
};
struct CeilingHitInfo{
    bool courtyarded = false;
    glm::vec3 point{0.0f};   // 接地点のワールド座標
    glm::vec3 normal{0.0f};  // 地面の法線
};

class Player : public Object
{
public:

    explicit Player(CollisionMesh& groundCollision,BlockWorld& blockWorld,const Transform& initialTransform = Transform(), glm::vec3 size = glm::vec3(1.0f));
    void Update(float deltaTime) override;
    void Draw(Shader& shader) override;
    void Draw(Shader& shader, const glm::vec3& eyeAnchor ,float deltaTime);

    //操作
    void MoveWithCameraOrientation(Camera& camera, float deltaTime);
    void JumpInput();
    void Jump();
    void TrunBlock(bool isBlock,BlockWorld& blockWorld,float deltaTime);
    
    

    //物理
    void UpdateGravity();
    void UpdatePhysics(float fixcedDeltaTime);

    //ゲッター・セッター
    glm::vec3 GetPosition() const;
    void SetPosition(const glm::vec3& pos);
    void SetMoveSpeed(float speed);
    void SetTexture(GLuint id);
    void SetScale(glm::vec3 scale);
    void SetblockWorld(BlockWorld* inputBlockWorld){blockWorld = inputBlockWorld;}  
    
    int getId() const { return id_; }
    glm::vec3 getCubemodeScale(){return cubeModeSize;}
    glm::vec3 getNormalScale(){return normalSize;}
    AABB getAABB() const { return aabb; } // AABBを返す
    bool getIsBlock() {return isBlock;}

private:
    // Camera& camera;
    AABB MakeAABB(const glm::vec3& position, const glm::vec3& size) const;
    //固有ID
    static inline int next_id_ = 1; // C++17以降はinline初期化が可能
    const int id_;                  // オブジェクト固有のID（変更不可にするためconst）
    //ボックス化
    bool isBlock = false;
    //地面関連

    //壁とのコリジョン
    glm::vec3 ResolveWallCollision(const glm::vec3& currentPos,const glm::vec3& desiredDelta) const;
   
    //床とのコリジョン
    GroundHitInfo CheckGroundCube();
    //天井とのコリジョン
    CeilingHitInfo CheckCeilingCube();

    void CollisionAABB(AABB inputAABB,glm::vec3& inputPosition);
    bool MoveAxis(int axis, float amount, glm::vec3& center, const glm::vec3& half);
    void MoveWithCollision(const glm::vec3& delta, glm::vec3& center, const glm::vec3& half);
    CollisionMesh& collisionMesh; // 地面のCollisionMeshへの参照
    BlockWorld* blockWorld = nullptr; // BlockWorldへのポインタ（必要に応じて使用）

    glm::vec3 velocity{0.0f};

    //床とのコリジョン


    //Ray関連
    const float rayOriginOffset   = 0.1f;  // 足元より少し上からRayを飛ばす
    const float groundedThreshold = 0.15f; // この距離以内なら接地とみなす

    //ジャンプ
    const float gravity   = -0.48f;
    const float maxFallSpeed = 0.2f;
    const float jumpForce =  0.15f;
    bool isCanJump = false;
    bool isJumpimg = false;
    bool isGrounded = false;
    bool isCourtyarded = false;
    bool isCourtyarded_prev = false;
    glm::vec3 pendingMove{0.0f};
    const float wallSkin = 0.005f;
    const float edgeCheckThreshold = 0.2f;

    //サイズ
    glm::vec3 size{0.0f};
    glm::vec3 cubeModeSize;
    glm::vec3 cubeModeSelectPosition;
    glm::vec3 normalSize;

    //
    GroundHitInfo groundHitInfo;
    CeilingHitInfo ceilingHitInfo;

    //AABB
    AABB aabb;
    //加速度と速度
    Kinematics kinematics;
    //描画に使用するオブジェクト
    Cube cube;
    ModelObject eyeModel;
    

    float moveSpeed;
};
