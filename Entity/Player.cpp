#include "Player.h"
#include "../BlockWrold.h"
#include "../Shader.h"
#include <iostream>
#include <cmath>

Player::Player(CollisionMesh& groundCollision,const Transform& initialTransform, glm::vec3 size)
    : Object(initialTransform),
    cube(1.0f),
    cubeModeSize(size),
    normalSize(size - glm::vec3(kPlayerNormalSizeReduction)),
      moveSpeed(6.0f),
      groundCollision(groundCollision),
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
    shader.setMat4("model", transform.GetModelMatrix());
    cube.SetTranformPosition(this->transform.GetPosition());
    cube.Draw(shader);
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
    // 移動量を変数に代入
    pendingMove += movement * moveSpeed * deltaTime; 
}


void Player::JumpInput(){
    GroundHitInfo ground = CheckGroundCube();
    if(Input::IsJumpJustPressed()&& ground.grounded){
        isCanJump = true;
    }
    if (ground.grounded && kinematics.velocity.y <= 0.0f)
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
void Player::UpdateGravity(float deltaTime){
    glm::vec3 movement(0.0f);
    transform.Translate(movement*deltaTime);
}
//物理形のアップデート
void Player::UpdatePhysics(float fixcedDeltaTime){
    GroundHitInfo ground = CheckGroundCube();
    CeilingHitInfo court = CheckCeilingCube();
    glm::vec3 curPos = transform.GetPosition();

    if(court.courtyarded){
        if(!isCourtyarded_prev){
            kinematics.velocity.y = 0.0f;
            curPos.y = court.point.y-size.y/2.0f;
        }
        if(kinematics.velocity.y>0.0f){
            kinematics.velocity.y = 0.0f;
        }
    }

    bool isFalling = kinematics.velocity.y<=0;//落下中かどうか
    //地面に接地しているかどうか
    if (ground.grounded && isFalling) {
        isJumpimg = false;
        kinematics.velocity.y = 0.0f;
        kinematics.acceleration.y = 0.0f;
        curPos.y = ground.point.y + size.y / 2.0f;
    } else {
        
        kinematics.acceleration.y = gravity;
    }

    Jump();
    kinematics.Integrate(fixcedDeltaTime);
    kinematics.velocity.y = std::max(kinematics.velocity.y, -maxFallSpeed);
    glm::vec3 resolved = ResolveHorizontalMovement(curPos, pendingMove);
    curPos.x += resolved.x;
    curPos.z += resolved.z;
    curPos.y += kinematics.velocity.y;

    transform.SetPosition(curPos);
    //AABB用の判定をアップデート
    glm::vec3 centerpos = transform.GetPosition()+glm::vec3(0.0f,size.y/2.0f,0.0f);
    aabb.Set(centerpos,cube.GetScale());
    //移動差分をリセット
    pendingMove = glm::vec3(0.0f); // 次フレーム用にリセット
    UpdateGravity(fixcedDeltaTime);
    isCourtyarded_prev = court.courtyarded;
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
        
        if (groundCollision.raycast(origin, dir, dist, normal)) {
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
        if (groundCollision.raycast(origin, dir, dist, normal)) {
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
            if (groundCollision.raycast(RayOrigin, dir, dist, normal)) {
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
            if (groundCollision.raycast(RayOrigin, dir, dist, normal)) {
                float maxAllowed = dist - half.z - wallSkin;
                if (maxAllowed < std::abs(result.z)) {
                    result.z = std::max(0.0f, maxAllowed) * (result.z > 0.0f ? 1.0f : -1.0f);
                }
            }
        }
    }

    return result;
}
glm::vec3 Player::ResolveHorizontalMovement(const glm::vec3& currentPos, glm::vec3 desiredDelta) const
{
    desiredDelta = ResolveWallCollision(currentPos, desiredDelta);

    return desiredDelta;
}