#include "Player.h"
#include "../BlockWrold.h"
#include "../Shader.h"
#include <iostream>
#include <cmath>
#include "../AudioManager.h"

Player::Player(CollisionMesh& groundCollision,BlockWorld& BlockWorld,const Transform& initialTransform, glm::vec3 size)
    : Object(initialTransform),
    cube(1.0f),
    eyeModel("/Users/x23029xx/Documents/GitHub/LeanGLAD/EyeBall.fbx"),
    cubeModeSize(size),
    normalSize(size - glm::vec3(kPlayerNormalSizeReduction)),
      moveSpeed(6.0f),
      collisionMesh(groundCollision),
      id_(next_id_++)
{
    this->size = size;
    cube.SetScale(size);
    std::cout << kinematics.velocity.y << std::endl;
}

void Player::Update(float deltaTime)
{
}

void Player::Draw(Shader& shader)
{
    eyeModel.Draw(shader);
    Draw(shader, transform.GetPosition(),0);
    shader.setMat4("model", transform.GetModelMatrix());
}

void Player::Draw(Shader& shader, const glm::vec3& eyeAnchor, float deltaTime)
{
    glm::vec3 PlayerPosition = this->transform.GetPosition();
    shader.setMat4("model", transform.GetModelMatrix());

    cube.SetTranformPosition(this->transform.GetPosition());
        
    cube.Draw(shader);

    if(isBlock){
        constexpr float Smoothness = 40.0f;
        float alphaSize = 1.0f - std::exp(-Smoothness * deltaTime);
        // カメラ位置を補間
        glDisable(GL_DEPTH_TEST);
        eyeModel.GetTransform().SetRotation(glm::vec3(0.0f,0,0.0f));
        eyeModel.SetPosition(glm::mix(eyeModel.GetPosition(), eyeAnchor+glm::vec3(0,0,-1)*(size.y/2.0f), alphaSize));
        eyeModel.Draw(shader);
        
        glEnable(GL_DEPTH_TEST);
    }else{
        constexpr float Smoothness = 20.0f;
        float alphaSize = 1.0f - std::exp(-Smoothness * deltaTime);
        // カメラ位置を補間
        if(kinematics.velocity.y>0.01f){//上昇中
            eyeModel.SetPosition(transform.GetPosition() + glm::vec3(0.0f, size.y-size.y/4.0f, 0.0f));
        }else{
            glm::vec3 smoothPos = glm::mix(eyeModel.GetPosition(), transform.GetPosition() + glm::vec3(0.0f, size.y-size.y/4.0f, 0.0f), alphaSize);
            float SmoothY = smoothPos.y;
            eyeModel.SetPosition(glm::vec3 (PlayerPosition.x,SmoothY,PlayerPosition.z));
            // eyeModel.SetPosition(glm::mix(eyeModel.GetPosition(), transform.GetPosition() + glm::vec3(0.0f, size.y-size.y/4.0f, 0.0f), alphaSize));
        }
        
        eyeModel.Draw(shader);
    }
}


//カメラ向きを基準に移動
void Player::MoveWithCameraOrientation(Camera& camera, float deltaTime)
{
    glm::vec3 forward = camera.Front;
    forward.y = 0.0f;
    forward = glm::normalize(forward);
    glm::vec3 ringt = camera.Right;
    ringt.y = 0.0f;
    ringt = glm::normalize(ringt);

    glm::vec3 movement(0.0f);

    movement += forward*Input::GetMoveInput().y;
    movement += ringt*Input::GetMoveInput().x;

    // 水平方向のみに制限
    movement.y = 0.0f;

    if (glm::length(movement) > 0.0f)
    {
        movement = glm::normalize(movement);
    }
    
    if(glm::length(movement) > 0.0001f && !this->isBlock){
        float angle = glm::degrees(std::atan2(-movement.x, -movement.z));
        eyeModel.GetTransform().SetRotation(glm::vec3(0.0f,angle,0.0f));
    }


    // 移動量を変数に代入
    pendingMove += movement * moveSpeed * deltaTime; 
}


void Player::JumpInput(){

    if(Input::IsJumpJustPressed()&& groundHitInfo.grounded){
        isCanJump = true;
    }
    if ( groundHitInfo.grounded && kinematics.velocity.y <= 0.0f)
    {
        isJumpimg = false;
    }
}
//ジャンプ
void Player::Jump()
{

    if (isCanJump)
    {
        isCanJump = false;
        float sizeJumpForce = (cubeModeSize.x+cubeModeSize.y+cubeModeSize.z)/3.0f;
        sizeJumpForce = std::sqrt(sizeJumpForce);
        kinematics.velocity.y = jumpForce*sizeJumpForce;
        isJumpimg = true;
        return;
    }


}
void Player::TrunBlock(bool isBlock,BlockWorld& blockWorld,float deltaTime){

    this->isBlock = isBlock;
    if(this->isBlock){
        // eyeModel.GetTransform().SetPosition(this->transform.GetPosition()+glm::vec3(0,0,-1)*(size.y/2.0f));
        //スムージング
        constexpr float Smoothness = 40.0f;
        float alphaSize = 1.0f - std::exp(-Smoothness * deltaTime);
        float alphaPos = 1.0f - std::exp(-Smoothness * deltaTime);
        // カメラ位置を補間
        size = glm::mix(size, cubeModeSize, alphaSize);

        kinematics.acceleration = glm::vec3 (0.0);
        kinematics.velocity= glm::vec3 (0.0);
        cube.SetScale(size);
        transform.SetPosition(glm::mix(transform.GetPosition(),blockWorld.SnapToGrid(transform.GetPosition(),cubeModeSize),alphaPos));
    }else{
        constexpr float Smoothness = 40.0f;
        float alphaSize = 1.0f - std::exp(-Smoothness * deltaTime);
        float alphaPos = 1.0f - std::exp(-Smoothness * deltaTime);
        // カメラ位置を補間
        size = glm::mix(size, normalSize, alphaSize);
        cube.SetScale(size);
    }
}

//重力
void Player::UpdateGravity(){
    kinematics.acceleration.y = gravity;
}


//AA
AABB Player::MakeAABB(const glm::vec3& position, const glm::vec3& size) const
{
    AABB box;
    box.Set(position, size);
    return box;
}

//物理のアップデート
void Player::UpdatePhysics(float fixcedDeltaTime){
   
    glm::vec3 curPos = transform.GetPosition();

    if(ceilingHitInfo.courtyarded){
        if(!isCourtyarded_prev){
            kinematics.velocity.y = 0.0f;
           
        }
        if(kinematics.velocity.y>0.0f){
            kinematics.velocity.y = 0.0f;
        }
    }

    bool isFalling = kinematics.velocity.y<=0;//落下中かどうか
    //地面に接地しているかどうか
    if (groundHitInfo.grounded && isFalling) {
        isJumpimg = false;
        kinematics.velocity.y = 0.0f;
        kinematics.acceleration.y = 0.0f;
    }
    kinematics.acceleration.y = gravity;

    Jump();
    kinematics.Integrate(fixcedDeltaTime);
    kinematics.velocity.y = std::max(kinematics.velocity.y, -maxFallSpeed);
    pendingMove+=kinematics.velocity;
    // glm::vec3 resolved = ResolveWallCollision(curPos,pendingMove);
    MoveWithCollision(pendingMove,curPos,size/2.0f);

    // curPos.x += pendingMove.x;
    // curPos.z += pendingMove.z;
    // curPos.y += pendingMove.y;
    aabb = MakeAABB(curPos,size/2.0f);
    // CollisionAABB(aabb,curPos);

    transform.SetPosition(curPos);
    
    //AABB用の判定をアップデート
    // glm::vec3 centerpos = transform.GetPosition()+glm::vec3(0.0f,size.y/2.0f,0.0f);
    // aabb.Set(centerpos,cube.GetScale());
    //移動差分をリセット
    pendingMove = glm::vec3(0.0f); // 次フレーム用にリセット
    isCourtyarded_prev = ceilingHitInfo.courtyarded;
}


//ポジション
void Player::SetPosition(const glm::vec3& pos)
{
    transform.SetPosition(pos);
}



//移動速度を設定
void Player::SetMoveSpeed(float speed)
{
    moveSpeed = speed;
}
//ポジションを設定
glm::vec3 Player::GetPosition() const
{
    return transform.GetPosition();
}

void Player::SetTexture(GLuint id){
    cube.SetTexture(id);
}
void Player::SetScale(glm::vec3 scale){
    size = scale;
    cubeModeSize = scale;
    normalSize = scale-kPlayerNormalSizeReduction;
    
    transform.SetScale(scale);
    cube.SetScale(scale);
}

//床との接触
GroundHitInfo Player::CheckGroundCube(){
    GroundHitInfo info;
    glm::vec3 half = size / 2.0f;
    //四角形のため四隅からレイを飛ばす
    glm::vec3 offsets[4] = {
        { half.x, 0.0f,  half.z},
        { half.x, 0.0f, -half.z},
        {-half.x, 0.0f,  half.z},
        {-half.x, 0.0f, -half.z}
    };
    for(const auto& offset : offsets){
        glm::vec3 origin = transform.GetPosition() + offset + glm::vec3(0.0f, rayOriginOffset - half.y, 0.0f);
        glm::vec3 dir(0.0f, -1.0f, 0.0f);
        float dist;
        glm::vec3 normal;
        
        if (collisionMesh.raycast(origin, dir, dist, normal)) {
            float distFromFeet = dist - rayOriginOffset;
            if(distFromFeet <= groundedThreshold){
                info.grounded = true;
                info.point  = origin + dir * dist - offset; // 地面との交点
                info.normal = normal;
                return info; 
            }
        }

    }
    info.grounded = false;
    return info;
}

// axis: 0=X, 1=Y, 2=Z
// 戻り値: 何かに当たったか
bool Player::MoveAxis(int axis, float amount, glm::vec3& center, const glm::vec3& half)
{
    center[axis] += amount;
    if (amount == 0.0f) return false;

    const float eps = 0.001f;  // 壁に張り付かないための隙間
    bool hit = false;

    AABB box(center - half, center + half); 
    auto hitBlocks = blockWorld->GetOverlappingBlocks(box);//時期にあたっているボックス全てを返す

    for (PlacedBlock* block : hitBlocks) {
        AABB blockAABB = block->object->GetAABB();
        const glm::vec3 blockMin = blockAABB.GetMin();
        const glm::vec3 blockMax = blockAABB.GetMax();

        // 前のブロックで動いた分を反映して、本当に重なっているか再確認(厳密な不等号)
        const glm::vec3 playerMin = center - half;
        const glm::vec3 playerMax = center + half;
        if (playerMax.x <= blockMin.x || playerMin.x >= blockMax.x ||
            playerMax.y <= blockMin.y || playerMin.y >= blockMax.y ||
            playerMax.z <= blockMin.z || playerMin.z >= blockMax.z) continue;

        hit = true;
        if (amount > 0.0f) {
            // +方向へ動いていた → ブロックの手前(min側)に止める
            center[axis] = blockMin[axis] - half[axis] - eps;
            if (axis == 1) {
                ceilingHitInfo.courtyarded = true;
                ceilingHitInfo.point = blockMin;
            }
        } else {
            // -方向へ動いていた → ブロックの向こう側(max側)に止める
            center[axis] = blockMax[axis] + half[axis] + eps;
            if (axis == 1) {
                groundHitInfo.grounded = true;
                groundHitInfo.point = blockMax;
            }
        }
    }
    return hit;
}

void Player::MoveWithCollision(const glm::vec3& delta, glm::vec3& center, const glm::vec3& half)
{
    groundHitInfo.grounded = false;
    ceilingHitInfo.courtyarded = false;

    if (MoveAxis(1, delta.y, center, half)) velocity.y = 0.0f;  // Yを先に解決
    if (MoveAxis(0, delta.x, center, half)) velocity.x = 0.0f;
    if (MoveAxis(2, delta.z, center, half)) velocity.z = 0.0f;
}



void Player::CollisionAABB(AABB inputAABB, glm::vec3& outPosition)
{
    auto hitBlocks = blockWorld->GetOverlappingBlocks(inputAABB);
    groundHitInfo.grounded = false;
    ceilingHitInfo.courtyarded = false;

    // プレイヤーの半サイズと中心(押し戻しのたびに更新していく)
    const glm::vec3 half   = (inputAABB.GetMax() - inputAABB.GetMin()) * 0.5f;
    glm::vec3       center = inputAABB.GetCenter();

    for (PlacedBlock* block : hitBlocks) {
        AABB blockAABB = block->object->GetAABB();
        const glm::vec3 bMin    = blockAABB.GetMin();
        const glm::vec3 bMax    = blockAABB.GetMax();
        const glm::vec3 bCenter = blockAABB.GetCenter();

        // 前のブロックで押し戻された位置を反映した最新のAABB
        const glm::vec3 pMin = center - half;
        const glm::vec3 pMax = center + half;

        // 各軸の重なり量(0以下なら、この軸で離れている=もう当たっていない)
        const float overlapX = std::min(pMax.x, bMax.x) - std::max(pMin.x, bMin.x);
        const float overlapY = std::min(pMax.y, bMax.y) - std::max(pMin.y, bMin.y);
        const float overlapZ = std::min(pMax.z, bMax.z) - std::max(pMin.z, bMin.z);
        if (overlapX <= 0.0f || overlapY <= 0.0f || overlapZ <= 0.0f) continue;

        // 各軸の押し戻し量(符号つき)。ブロックの中心との位置関係で向きを決める
        const float pushX = (center.x < bCenter.x) ? -(pMax.x - bMin.x) :  (bMax.x - pMin.x);
        const float pushY = (center.y < bCenter.y) ? -(pMax.y - bMin.y) :  (bMax.y - pMin.y);
        const float pushZ = (center.z < bCenter.z) ? -(pMax.z - bMin.z) :  (bMax.z - pMin.z);

        const float ax = std::fabs(pushX);
        const float ay = std::fabs(pushY);
        const float az = std::fabs(pushZ);

        // めり込みが最も小さい軸だけで押し戻す
        if (ay <= ax && ay <= az) {
            center.y += pushY;
            if (pushY > 0.0f) {                 // 上に押し出された = 足元に接触
                groundHitInfo.grounded = true;
                groundHitInfo.point    = bMax;
            } else {                            // 下に押し出された = 頭が接触
                ceilingHitInfo.courtyarded = true;
                ceilingHitInfo.point       = bMin;
            }
        }
        else if (ax <= az) {
            center.x += pushX;
        }
        else {
            center.z += pushZ;
        }
    }

    outPosition = center;
}



//天井とのコリジョン
CeilingHitInfo Player::CheckCeilingCube(){
    CeilingHitInfo info;
    glm::vec3 half = size / 2.0f;
    //四角形のため四隅からレイを飛ばす
    glm::vec3 offsets[4] = {
        { half.x, 0.0f,  half.z},
        { half.x, 0.0f, -half.z},
        {-half.x, 0.0f,  half.z},
        {-half.x, 0.0f, -half.z}
    };
    //移動している時壁があったら
    //x移動のコリジョン
    for(const auto& offset : offsets){
        glm::vec3 origin = transform.GetPosition() + offset + glm::vec3(0.0f,half.y-rayOriginOffset, 0.0f);
        glm::vec3 dir(0.0f, 1.0f, 0.0f);
        //xがどっちの方向か
        float dist; 
        glm::vec3 normal;
        if (collisionMesh.raycast(origin, dir, dist, normal)) {
            float distFromFeet = dist - rayOriginOffset;
            if(distFromFeet <= groundedThreshold){
                info.courtyarded = true;
                info.point  = origin + dir * dist - offset; // 地面との交点
                info.normal = normal;
                return info; // この角の真下に地面が無い = 崖
            }
        }
    }
    info.courtyarded = false;
    return info;
}
//壁とのコリジョン
//desiredはtransformの移動量
glm::vec3 Player::ResolveWallCollision(const glm::vec3& currentPos, const glm::vec3& desiredDelta) const
{
    glm::vec3 result = desiredDelta;
    glm::vec3 half = size / 2.0f;
    glm::vec3 offset = half - glm::vec3(0.05f);
    //四角形のため四隅からレイを飛ばす
    glm::vec3 offsetsX[4] = {
        { 0, offset.y,  offset.z},
        { 0, offset.y, -offset.z},
        { 0,-offset.y,  offset.z},
        { 0,-offset.y, -offset.z}
        
    };

    glm::vec3 offsetsZ[4] = {
        { offset.x, offset.y,  0},
        { offset.x,-offset.y,  0},
        {-offset.x, offset.y,  0},
        {-offset.x,-offset.y,  0}
    };
    //移動している時壁があったら
    //x移動のコリジョン
    for(const auto& offset : offsetsX){
        glm::vec3 RayOrigin = currentPos + offset;
        if (std::abs(result.x) > 0.0001f) {
            //xがどっちの方向か
            glm::vec3 dir(result.x > 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f);
            float dist; glm::vec3 normal;
            if (collisionMesh.raycast(RayOrigin, dir, dist, normal)) {
                //壁との距離を求める
                float maxAllowed = dist - half.x - wallSkin;
                if (maxAllowed < std::abs(result.x)) {
                    result.x = std::max(0.0f, maxAllowed) * (result.x > 0.0f ? 1.0f : -1.0f);
                }
            }
        }
    }

    for(const auto& offset : offsetsZ){
        glm::vec3 RayOrigin = currentPos + offset;
        //z移動のコリジョン
        if (std::abs(result.z) > 0.0001f) {
            glm::vec3 dir(0.0f, 0.0f, result.z > 0.0f ? 1.0f : -1.0f);
            float dist; glm::vec3 normal;
            if (collisionMesh.raycast(RayOrigin, dir, dist, normal)) {
                float maxAllowed = dist - half.z - wallSkin;
                if (maxAllowed < std::abs(result.z)) {
                    result.z = std::max(0.0f, maxAllowed) * (result.z > 0.0f ? 1.0f : -1.0f);
                }
            }
        }
    }

    return result;
}
