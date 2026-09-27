#include "Game.h"
#include "Shader.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Shapes/Plane.h"
#include "Shapes/Cube.h"

namespace
{
    float lastX = 400.0f;
    float lastY = 300.0f;
    bool firstMouse = true;
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    Game* game = static_cast<Game*>(glfwGetWindowUserPointer(window));
    static double lastX = xpos;
    static double lastY = ypos;

    float xoffset = static_cast<float>(xpos - lastX);
    float yoffset = static_cast<float>(ypos - lastY);

    lastX = xpos;
    lastY = ypos;

    if(glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT)){
        game->camera.ProcessMouseMovement(
            xoffset * game->camera.MouseSensitivity,
            -yoffset * game->camera.MouseSensitivity
        );
    }
    if(glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE)){
        game->camera.ProcessMousePan(
            -xoffset * game->camera.MousePanSensitivity,
            -yoffset * game->camera.MousePanSensitivity
        );
    }
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    Game* game = static_cast<Game*>(glfwGetWindowUserPointer(window));
    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_MIDDLE) == GLFW_PRESS)
    {
       
    }
     game->camera.ProcessMouseForward(
            yoffset*game->camera.MouseForwardSensitivity
        );
}


Game::Game()
    : state(GameState::StageSelect),
    player(collisionmesh,Transform(), glm::vec3(1.0f)),

      blockWorld(collisionmesh,1.0),
    shader(
          "../Shaders/VertexShader.SHADER",
          "../Shaders/FragmentShader.SHADER"
      )
{
}

void Game::Initialize()
{

    videoTexture.load("../PlayVideo.mov");
    videoTexture.setFlipVertical(true);   // 上下反転(映像が逆さまに映る場合)
    videoTexture.setLooping(true); // 終端でループ再生
    isGoal = false;
    isGoalPrev = false;
    // ★ アルファブレンディングを有効化
    glEnable(GL_BLEND);
    // 重なり合った際の色の計算方法を指定 (前景色のAlpha値で合成)
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    player.SetPosition(glm::vec3{0.0,0.01f,0.0});

    // //シェーダーの作成
    // shader = Shader("../Shaders/VertexShader.SHADER", "../Shaders/FragmentShader.SHADER");
    // ★ OpenGL初期化完了後にテクスチャを読み込む
    cubeTexture = std::make_unique<Texture>("../Textures/NormalBox.png");
    wallTexture = std::make_unique<Texture>("../Textures/wall.png");
    logoTexture = std::make_unique<Texture>("../Textures/title.png");
    goalTexture = std::make_unique<Texture>("../Textures/goal.png");
    planeTexture = std::make_unique<Texture>("../Textures/plane.png");
    startTexture = std::make_unique<Texture>("../Textures/StartButton.png");
    blockTextures = BlockTextures{
        cubeTexture->GetID(),
        wallTexture->GetID(),
        goalTexture->GetID(),
        planeTexture->GetID(),
        cubeTexture->GetID()
    };
    blockWorld.SetBlockTextures(blockTextures);
    shader.use();
    shader.setInt("texture1",0);
    shader.setInt("texture2",1);
    player.SetTexture(cubeTexture->GetID());

    // blockWorld.LoadCubeStateFromFile("/Users/x23029xx/Documents/GitHub/LeanGLAD/coordinates_new.txt");
}



void Game::Update(float dt){
    if (state != previousState) {
        if (state == GameState::Playing) {
            ReroadStage();
        }

        previousState = state; // 現在の状態を保存
    }
    // 状態が変更されたかを検知
    FixcedUpdate(dt);
    switch (state)
    {
    case GameState::Title:
        UpdateTitle(dt);
        break;
    case GameState::StageSelect:
        UpdateStageSelect(dt);
        break;
    case GameState::Playing:
        UpdatePlaying(dt);
        break;

    case GameState::Goal:
        break;

    case GameState::Result:
        break;

    case GameState::Editor:
        UpdateEditor(dt);
        break;
    }
}


void Game::UpdateTitle(float dt){
    
    if(Input::IsJumpJustPressed()){
        state = GameState::StageSelect;
        
    }
    if(Input::IsKeyJustPressed(GLFW_KEY_E)){
        state = GameState::Editor;
    }
    shader.use();

    // 画面をクリアするときの背景色を設定（暗い青緑色）
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    // 設定した色でカラーバッファ（画面）を実際に塗りつぶしてクリア
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);




    glDepthMask(GL_FALSE); // 透過描画中は深度バッファへの書き込みを止める
    //動画を描画
    Cube movieBG(1.0,videoTexture.textureID());
    float movieAspectRatio = videoTexture.width() / videoTexture.height();
    float movieTargetHeight = 2.0f;
    float movieTargetWidth  = movieTargetHeight * movieAspectRatio; // 比率に合わせて幅を決定
    movieBG.SetScale({ movieTargetWidth, movieTargetHeight, 1.0f });
    movieBG.SetTranformPosition({0.0,0.0,0.0});
    movieBG.Draw(shader);

    //タイトルロゴ
    Cube title(1.0,logoTexture->GetID());
    // 基準となるサイズを決定（例: 高さを 2.0 に固定する場合）
    // アスペクト比（幅 ÷ 高さ）を計算
    // テクスチャの幅と高さを取得
    float titleImgWidth  = static_cast<float>(logoTexture->GetWidth());
    float titleImgHeight = static_cast<float>(logoTexture->GetHeight())*2.0;
    float titleAspectRatio = titleImgWidth /titleImgHeight;
    float titleTargetHeight = 0.9f;
    float titleTargetWidth  = titleTargetHeight * titleAspectRatio; // 比率に合わせて幅を決定
    // スケールを設定（Z軸は平面描画のため 1.0f）
    title.SetScale({ titleTargetWidth,titleTargetHeight, 1.0f });
    title.SetTranformPosition({0.0,0.5,0.0});
    title.Draw(shader);

     //ボタンでスタート
    Cube startButton(1.0,startTexture->GetID());
    float startImgWidth  = static_cast<float>(startTexture->GetWidth());
    float startImgHeight = static_cast<float>(startTexture->GetHeight())*2.0;
    float startButtonAspectRatio = startImgWidth/startImgHeight;
    // 基準となるサイズを決定（例: 高さを 2.0 に固定する場合）
    float startTargetHeight = 0.3f;
    float startTargetWidth  = startTargetHeight * startButtonAspectRatio; // 比率に合わせて幅を決定
    // スケールを設定（Z軸は平面描画のため 1.0f）
    startButton.SetScale({ startTargetWidth,startTargetHeight, 1.0f });
    startButton.SetTranformPosition({0.0,-0.7,0.0});
    startButton.Draw(shader);

    glDepthMask(GL_TRUE); // 透過描画中は深度バッファへの書き込みを止める
  


    
    shader.setMat4("projection", 1);
    shader.setMat4("view",1);
    videoTexture.update(dt); // FPSに合わせて内部で自動的にフレームを進める

}

void Game::UpdateStageSelect(float dt){
    shader.use();
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    // 設定した色でカラーバッファ（画面）を実際に塗りつぶしてクリア
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    stageSelector.detectStages("/Users/x23029xx/Documents/GitHub/LeanGLAD/Stages");
    stageSelector.handleInput();
    stageSelector.Draw(shader);
    camera.Follow(stageSelector.GetStageCubePosition(),dt);


    currentStageName = stageSelector.GetSelectedStageNameAndPath();
    if(Input::IsJumpJustPressed()){
        state = GameState::Playing;
    }
    // shader.setMat4("projection", 1);
    // shader.setMat4("view",1);
    projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    view = camera.GetViewMatrix();
    shader.setMat4("projection", projection);
    shader.setMat4("view",view);
}

void Game::UpdatePlaying(float dt){


    if(Input::IsKeyJustPressed(GLFW_KEY_E)){
        state = GameState::Editor;
    }
    if(Input::IsBecomeBlockJustPressed()){
        //ブロックセレクトに入った時
        if(!isBlocksSlectPrev){
            // selectCube = player.GetPosition();
        }
        isBlocksSlect = !isBlocksSlect;
    }
    shader.use();
    //カメラの移動
    //テクスチャをミックスする度合いを変更
    // trans = glm::rotate(trans, (float)glfwGetTime(), glm::vec3(0.0f, 0.0f, 1.0f));
    // 画面をクリアするときの背景色を設定（暗い青緑色）
    glClearColor(101.0f/255.0f, 187.0f/255.0, 233.0f/255.0, 1.0f);
    // 設定した色でカラーバッファ（画面）を実際に塗りつぶしてクリア
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //ゴールに当たったか
    PlacedBlock* selectEndingBlock;
    ObjectEvent event = blockWorld.CheckEnter(player.getAABB(),&selectEndingBlock);
    if(event == ObjectEvent::GoalReached){
        std::cout << "EndingStart" << std::endl;
        isGoal = true;
        selectEndingBlock->isShown = false;
    }
    //ゴール判定
    if(isGoal){
        goalSequencer.Update(dt);
        GoalAnimation(dt);
        //描画
        player.Draw(shader);
        player.TrunBlock(isBlocksSlect,blockWorld,dt);
        blockWorld.DrawAll(shader,dt);
        //カメラ反映
        projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        view = camera.GetViewMatrix();
        shader.setMat4("projection", projection);
        shader.setMat4("view",view);
        irisTransition.Update(dt);
        irisTransition.Draw(framebufferWidth,framebufferHeight);
        if(!isGoalPrev){//ゴールアニメーション開始
            player.SetTexture(goalTexture->GetID());
            if (selectEndingBlock) player.SetPosition(selectEndingBlock->position);

            goalSequencer.After(1,[this]() { goalAnimationStep++;});

            goalSequencer.After(1,[this]() { 
                irisTransition.Stop();
                irisTransition.Start(false,1);
            });
            
            goalSequencer.After(1,[this]() { 
                if(stageSelector.SetSelectedStageIndex(stageSelector.GetSelectedStageIndex()+1)){
                    ReroadStage();
                }else{
                    state = GameState::Title;
                }
            });
        }
        isGoalPrev = isGoal;
        return;
    }
    isGoalPrev = isGoal;
    if(isBlocksSlect){
        if(!isBlocksSlectPrev){
            std::cout << "isBlockSelectPrev" << std::endl;
            selectPlacedBlock = blockWorld.PlaceBlock(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale()), "Cube", player.getCubemodeScale(), false);
        }
        //カメラの前方向ベクトルを取得し、y成分を0にして水平移動のみを考慮
        glm::vec3 front = camera.Front;
        front.y = 0;

        glm::vec3 right = camera.Right;
        right = glm::normalize(right);
        //4方向にする
        if(abs(right.x)>=abs(right.z)){
            right.z=0;
        } else{
            right.x=0;
        }
        right = glm::sign(right);

        glm::vec3 cameraUp = camera.Up;
        glm::vec3 Up = {0.0,1.0,0.0};

        glm::vec3 movement(0.0f);
        // std::cout << selectBlock->position.x << " " ;
        // std::cout << selectBlock->position.y << " " ;
        // std::cout << selectBlock->position.z << std::endl;
        
        //ブロックの上か下にブロックがある場合は上下移動を優先する　
        glm::vec3 isUpBlock = blockWorld.SnapToGrid(selectPlacedBlock->position+Up*selectPlacedBlock->objectSize,glm::vec3(1.0));
        glm::vec3 isDownBlock = blockWorld.SnapToGrid(selectPlacedBlock->position-Up*selectPlacedBlock->objectSize,glm::vec3(1.0));

        //ブロックの上か下にブロックがある場合は上下移動を優先する
        if(blockWorld.CheckBlockSelectedPos(isUpBlock)||blockWorld.CheckBlockSelectedPos(isDownBlock)){
            movement += Up*Input::GetJustMoveInput().y;
            if(!blockWorld.CheckBlockSelectedPos(isUpBlock)&&movement.y>0){//上にブロックがない場合は上に移動できる
                movement.y = 0;
                movement += front*Input::GetJustMoveInput().y;
            }else if(!blockWorld.CheckBlockSelectedPos(isDownBlock)&&movement.y<0){//下にブロックがない場合は下に移動できる
                
                movement.y = 0;
                movement += front*Input::GetJustMoveInput().y;
            }
        }else{
            movement += front*Input::GetJustMoveInput().y;
        }

        movement += right*Input::GetJustMoveInput().x;

        //プレイヤーの移動方向の座標
        glm::vec3 movePos=blockWorld.SnapToGrid(selectPlacedBlock->position +movement*selectPlacedBlock->objectSize,glm::vec3(1.0));
        // std::cout << movePos.x << " ";
        // std::cout << movePos.y << " ";
        // std::cout << movePos.z << std::endl;
        //移動方向にブロックがあるか
        if(blockWorld.CheckBlockSelectedPos(movePos)&&movePos!=selectPlacedBlock->position){
            std::cout << "isBlock" << std::endl;
            selectPlacedBlock= blockWorld.GetBlockSelected(movePos);
            
        }
        camera.Follow(selectPlacedBlock->position,dt);
        camera.FollowRotate(selectPlacedBlock->position, 100.0,dt);
        isBlocksSlectPrev = true;
    }else{
         
        //自分以外のブロックに移動していた場合
        if(isBlocksSlectPrev){
            //移動地点のブロックを削除
            blockWorld.DeleteBlockSelected(player.GetPosition(),"Cube");
            //
            if(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale())!=selectPlacedBlock->position){
                blockWorld.PlaceBlock(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale()), "Cube", player.getCubemodeScale(), true);
                player.SetPosition(selectPlacedBlock->position); 
                player.SetScale(selectPlacedBlock->objectSize);
                blockWorld.DeleteBlockSelected(selectPlacedBlock->position,"Cube");
            }
        }
        isBlocksSlectPrev = false;
        //カメラ関連
        camera.Follow(player.GetPosition(),dt);
        camera.FollowRotate(player.GetPosition(), 100.0,dt);
        player.MoveWithCameraOrientation(camera,dt);
        player.JumpInput();
    }

    //描画
    player.Draw(shader);
    player.TrunBlock(isBlocksSlect,blockWorld,dt);
    blockWorld.DrawAll(shader,dt);


    //カメラ反映
    projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    view = camera.GetViewMatrix();
    shader.setMat4("projection", projection);
    shader.setMat4("view",view);

    irisTransition.Update(dt);
    irisTransition.Draw(framebufferWidth,framebufferHeight);

    if(player.GetPosition().y<-10.0f){
        player.SetPosition(playerStartPos);
    }




}



void Game::UpdateEditor(float dt){
    stageEditor.UpdateEditor(dt);
    stageEditor.PlaceBlockByMouse(collisionmesh,blockWorld,view,projection);
    stageEditor.RemoveBlockByMouse(collisionmesh,blockWorld,view,projection);
    stageEditor.SelectBlockByMouse(collisionmesh,blockWorld,view,projection);
    if(Input::IsKeyJustPressed(GLFW_KEY_P)){
        state = GameState::Playing;
    }
    shader.use();
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    // 設定した色でカラーバッファ（画面）を実際に塗りつぶしてクリア
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    
    //マウス入力
     if(Input::IsKeyPressed(GLFW_KEY_Z)){
        blockWorld.SaveToFile(stageSelector.GetSelectedStageNameAndPath(),stageSelector.GetSelectedFileName());
    }
    if(Input::IsKeyPressed(GLFW_KEY_X)){
        blockWorld.LoadCubeStateFromFile(stageSelector.GetSelectedStageNameAndPath());
    }

    //地形の描画
    shader.setInt("texture1",0);
    blockWorld.DrawAll(shader,dt);

    //カメラ反映
    projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
    view = camera.GetViewMatrix();
    shader.setMat4("projection", projection);
    shader.setMat4("view",view);
}

void Game::FixcedUpdate(float delta_Time){
    static float accumulator = 0.0f;
    accumulator += delta_Time;
    const float fixedDeltaTime = 1.0f / 60.0f;
    while(accumulator >= fixedDeltaTime){
        // ここで状態の更新やプレイヤのUpdateを固定時間で行う
        if(state == GameState::Playing){
            player.UpdatePhysics(fixedDeltaTime);
        }
        accumulator -= fixedDeltaTime;
    }
}


void Game::ReroadStage(){
    camera.SetFollowDistance(cameraFollowDistance);
    camera.SetYawAndPitch(cameraStartYaw,cameraStartPitch);
    goalSequencer.IsFinished();
    player.SetTexture(cubeTexture->GetID());
    irisTransition.Stop();
    irisTransition.Start(true,1);
    blockWorld.DeleteAllBlocks(); // すべてのブロックを削除
    collisionmesh.removeTrianglesEverything(); // コリジョンメッシュもクリア
    blockWorld.SetBlockTextures(blockTextures);
    currentStageName = stageSelector.GetSelectedStageNameAndPath();
    blockWorld.LoadCubeStateFromFile(currentStageName);
    player.SetPosition(playerStartPos);
    isGoal = false;
    goalAnimationStep = 0;
}

void Game::GoalAnimation(float deltaTime){
    switch (goalAnimationStep)
    {
        case 0:
            camera.SetFollowDistance(endingCameraFollowDistance);
            camera.Follow(player.GetPosition(),deltaTime);
            break;
        case 1:
            glm::vec3 movePos = player.GetPosition()+glm::vec3{0.0,0.5,0.0};
            player.SetPosition(movePos);
            camera.LookAt(player.GetPosition());
            break;
    }
}
