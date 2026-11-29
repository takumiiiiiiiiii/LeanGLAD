#pragma once
#include <glad/glad.h> // include glad to get all the required OpenGL headers
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "Entity/Player.h"
#include "Camera.h"
#include "Shader.h"
#include "Shapes/Plane.h"
#include "Collision/CollisionMesh.h"
#include "Shapes/Cube.h"
#include "BlockWrold.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "global.h"
#include "StageEditor.h"
#include "Texture.h"
#include "Entity/Object.h"
#include "StageSelecter.h"
#include "VideoTexture.h"
#include "IrisTransition.h"
#include "Sequencer.h"
#include "Audio.h"
#include "AudioManager.h"
#include "CharTexture.h"
#include <memory>
#include "Shapes/CubeGroup.h"
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xpos, double ypos);

enum class GameState
{
    Title,
    StageSelect,
    Playing,
    Goal,
    Result,
    Ending,
    Editor
};


// 画面の初期サイズ（幅と高さ）
class Game{
    public:
    bool isBlocksSlect=false;
    bool isBlocksSlectPrev = false;
    //
    bool isPose;
    PlacedBlock* selectPlacedBlock;
    
    GameState state;
    GameState previousState = GameState::Title; // 前フレームの状態を保持
    Player player;

    glm::vec3 playerStartPos = glm::vec3{0.0,0.51f,0.0};
    Camera camera;
    float cameraStartYaw = -90;
    float cameraStartPitch = 20;
    float cameraFollowDistance = 10;
    Shader shader;
    Shader shader2D;
    Shader shaderChar;
    BlockWorld blockWorld;
    //画像のミックス具合
    float mix;
    //テクスチャ
    BlockTextures blockTextures;
    std::unique_ptr<Texture> cubeTexture;
    std::unique_ptr<Texture> goalTexture;
    std::unique_ptr<Texture> goalTextTexture;
    std::unique_ptr<Texture> planeTexture;
    std::unique_ptr<Texture> wallTexture;
    std::unique_ptr<Texture> logoTexture;
    std::unique_ptr<Texture> startTexture;
    std::unique_ptr<Texture> stageSelectTexture;
    std::unique_ptr<Texture> EndingTextTexture;
    std::unique_ptr<Texture> poseTextTexture;
    std::unique_ptr<Texture> whiteTexture;
    std::unique_ptr<Texture> blackTexture;
    std::unique_ptr<Texture> specularMapTexture;


    

    //マトリクス
    glm::mat4 projection;
    glm::mat4 view;
    //エディター
    StageEditor stageEditor;
    //ステージセレクター
    StageSelecter stageSelector;
    //現在のステージ名
    std::string currentStageName;
    //コリジョン
    CollisionMesh collisionmesh;
    //ビデオ
    VideoTexture videoTexture;
    //アイリスイン
    IrisTransition irisTransition;
    //テキスト描画
    CharTexture charTexture;
    //シーケンス処理
    Sequencer titleSequencer;
    Sequencer goalSequencer;

    AudioManager audioManager;
    std::unique_ptr<Cube> lightCube;

    //
    float endingCameraFollowDistance=8;

    Game();
    void Initialize();
    void Update(float dt);
    void UpdateTitle(float dt);
    void UpdateStageSelect(float dt);
    void UpdatePlaying(float dt);
    void UpdateEditor(float dt);
    void UpdateEnding(float dt);
    void FixcedUpdate(float dt);
    
    void ReroadStage();
    void UpdateGoal(float deltaTime){
        goalSequencer.Update(deltaTime);
    }
    void GoalAnimation(float deltaTime);
    void ShowCursol(PlacedBlock* placedBlock);
    void ShowEye(PlacedBlock* currentSelectBlock,float deltaTime);
    void DrawLight();


    private:
    bool isGoal;
    bool isGoalPrev;
    //ゴールアニメーション
    int goalAnimationStep = 0;
};
