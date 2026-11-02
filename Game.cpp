#include "Game.h"
#include "Shader.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "Shapes/Plane.h"
#include "Shapes/Cube.h"
#include "Shapes/Sprite2D.h"

namespace
{
    float lastX = 400.0f;
    float lastY = 300.0f;
    bool firstMouse = true;
}
glm::vec3 pointLightPositions[] = {
	glm::vec3( 0.7f,  0.2f,  2.0f),
	glm::vec3( 2.3f, -3.3f, -4.0f),
	glm::vec3(-4.0f,  2.0f, -12.0f),
	glm::vec3( 0.0f,  0.0f, -3.0f)
};  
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
      blockWorld(collisionmesh,1.0),
      player(collisionmesh,blockWorld,Transform(), glm::vec3(1.0f)),
    shader(
          "../Shaders/VertexShader.SHADER",
          "../Shaders/FragmentShader.SHADER"
      ),
    shader2D(
          "../Shaders/VertexShader2D.SHADER",
          "../Shaders/FragmentShader2D.SHADER"
    ),
    shaderChar(
          "../Shaders/VertexShaderChar.SHADER",
          "../Shaders/FragmentShaderChar.SHADER"
    )
{
}

void Game::Initialize()
{
    isPose = false;
    audioManager.loadSE("Jump","/Users/x23029xx/Documents/GitHub/LeanGLAD/Sounds/jump.wav");
    audioManager.loadSE("Select","/Users/x23029xx/Documents/GitHub/LeanGLAD/Sounds/select.wav");
    audioManager.loadSE("Big","/Users/x23029xx/Documents/GitHub/LeanGLAD/Sounds/big.wav");
    audioManager.loadSE("Small","/Users/x23029xx/Documents/GitHub/LeanGLAD/Sounds/small.wav");
    audioManager.loadSE("Clear","/Users/x23029xx/Documents/GitHub/LeanGLAD/Sounds/stageClear.wav");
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
    goalTextTexture = std::make_unique<Texture>("../Textures/StageClear.png");
    EndingTextTexture = std::make_unique<Texture>("../Textures/ThankYou.png");
    stageSelectTexture = std::make_unique<Texture>("../Textures/StageSelectText.png");
    poseTextTexture = std::make_unique<Texture>("../Textures/PoseMenew.png");
    whiteTexture = std::make_unique<Texture>("../Textures/white.png");
    blackTexture = std::make_unique<Texture>("../Textures/black.png");
    specularMapTexture = std::make_unique<Texture>("../Textures/container2_specular.png");
    lightCube = std::make_unique<Cube>(1.0f);

    blockTextures = BlockTextures{
        cubeTexture->GetID(),
        wallTexture->GetID(),
        goalTexture->GetID(),
        planeTexture->GetID(),
        cubeTexture->GetID()
    };
    blockWorld.SetBlockTextures(blockTextures);
    player.SetTexture(cubeTexture->GetID());
    shader2D.use();
    shader2D.setInt("texture1", 0);
    shader.use();
    shader.setInt("texture1",0);
    shader.setInt("texture2",1);
    shader.setInt("isLightSource",0);
    //マテリアル
    shader.setVec3("material.ambient", glm::vec3(1.0f,1.0f,1.0f));
    shader.setVec3("material.diffuse", glm::vec3(1.0f,1.0f,1.0f));
    shader.setVec3("material.specular", glm::vec3(0.5f,0.5f,0.5f));
    shader.setFloat("material.shininess", 32.0f);
    //ライト
    // shader.setVec3("light.direction",glm::vec3(-0.2f, -1.0f, -0.3f)); 	    
    // shader.setVec3("light.ambient",  glm::vec3(0.2f, 0.2f, 0.2f));
    // shader.setVec3("light.diffuse",  glm::vec3(0.5f, 0.5f, 0.5f)); // darken diffuse light a bit
    // shader.setVec3("light.specular", glm::vec3(1.0f, 1.0f, 1.0f)); 

    // shader.setFloat("pointLights[0].constant", 1.0f);
    player.SetblockWorld(&blockWorld);
    //ふちだけ鏡面反射させるテクスチャを貼る
    shader.setInt("material.specular", 1);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, specularMapTexture->GetID()); 
     

    stageSelector.detectStages("/Users/x23029xx/Documents/GitHub/LeanGLAD/Stages");
    stageSelector.SetCubesTexture(cubeTexture->GetID());
    charTexture.Init();
    audioManager.playBGM("../Sounds/Stage.wav");   // ループ再生
    audioManager.setBGMVolume(0.5f);
    // blockWorld.LoadCubeStateFromFile("/Users/x23029xx/Documents/GitHub/LeanGLAD/coordinates_new.txt");
}

void Game::Shutdown()
{
}



void Game::Update(float dt){
    if (state != previousState) {
        if (state == GameState::Playing) {
            ReroadStage();
        }
        if (state == GameState::Title) {
            audioManager.playBGM("../Sounds/Stage.wav");   // ループ再生
            irisTransition.Stop();
            irisTransition.Start(true,1);
        }
        if (state == GameState::Ending) {
            audioManager.stopBGM();
            audioManager.playBGM("/Users/x23029xx/Documents/GitHub/LeanGLAD/Sounds/thankYou.wav");
            irisTransition.Stop();
            irisTransition.Start(true,1);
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
    case GameState::Ending:
        UpdateEnding(dt);
        break;

    case GameState::Editor:
        UpdateEditor(dt);
        break;
    }
}


void Game::UpdateTitle(float dt){
    //  audioManager.playSE("Jump");    
    

    if(Input::IsJumpJustPressed()){
        stageSelector.SetSelectedStageIndex(0);
        state = GameState::Playing;
    }
    if(Input::IsKeyJustPressed(GLFW_KEY_E)){
        state = GameState::Editor;
    }
    shader2D.use();
    // 画面をクリアするときの背景色を設定（暗い青緑色）
    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
    // 設定した色でカラーバッファ（画面）を実際に塗りつぶしてクリア
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);




    glDepthMask(GL_FALSE); // 透過描画中は深度バッファへの書き込みを止める

    //動画を描画
   // --- ループの外(初期化時)---
    Sprite2D movieBG(videoTexture.textureID(),
                    videoTexture.width(),
                    videoTexture.height());
    movieBG.SetHeightKeepAspect(2.0f, windowAspect);   // 高さ2.0 = 画面の高さいっぱい
    movieBG.SetPosition({ 0.0f, 0.0f });
    movieBG.Draw(shader2D);
    //タイトルロゴ
    Sprite2D title(logoTexture->GetID(),
               logoTexture->GetWidth(),
               logoTexture->GetHeight());
    title.SetHeightKeepAspect(0.9f, windowAspect);
    title.SetPosition({ 0.0f, 0.5f });
    title.Draw(shader2D);

    //ボタンでスタート
    Sprite2D startButton(startTexture->GetID(),
                     startTexture->GetWidth(),
                     startTexture->GetHeight());

    // スケールを設定（Z軸は平面描画のため 1.0f）
    startButton.SetHeightKeepAspect(0.3f, windowAspect);
    startButton.SetPosition({ 0.0f, -0.7f });
    startButton.Draw(shader2D);
    

    glDepthMask(GL_TRUE); // 透過描画中は深度バッファへの書き込みを止める
    irisTransition.Update(dt);
    irisTransition.Draw(framebufferWidth,framebufferHeight);

    shader.setMat4("projection", 1);
    shader.setMat4("view",1);
    videoTexture.update(dt); // FPSに合わせて内部で自動的にフレームを進める
    

}

void Game::UpdateStageSelect(float dt){
    
    // shader.use();
    glClearColor(0.95f, 0.95f, 0.95f, 1.0f);
    // 設定した色でカラーバッファ（画面）を実際に塗りつぶしてクリア
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    shader.use();
    shader.setVec3("lightPos",lightPos);
    stageSelector.handleInput();
    stageSelector.Draw(shader);
    camera.Follow(stageSelector.GetStageCubePosition(),dt);

    currentStageName = stageSelector.GetSelectedStageNameAndPath();
    if(Input::IsJumpJustPressed()){
        state = GameState::Playing;
    }

    projection = glm::perspective(glm::radians(camera.Zoom), windowAspect, 0.1f, 100.0f);
    view = camera.GetViewMatrix();
    shader.setMat4("projection", projection);
    shader.setMat4("view",view);
    DrawLight();

    //ステージセレクトテキスト
    shader2D.use();
    Sprite2D stageSelectText(stageSelectTexture->GetID(),stageSelectTexture->GetWidth(),stageSelectTexture->GetHeight());
    stageSelectText.SetHeightKeepAspect(0.2f, windowAspect);
    stageSelectText.SetPosition({ 0.0f, 0.7f });
    stageSelectText.Draw(shader2D);

    // //文字
    std::string  stageNumText= "Stage"+std::to_string(stageSelector.GetSelectedStageIndex()+1);
    const float textX = 890.0f * static_cast<float>(framebufferWidth) / static_cast<float>(SCR_WIDTH);
    const float textY = 690.0f * static_cast<float>(framebufferHeight) / static_cast<float>(SCR_HEIGHT);
    glm::mat4 textProjection = glm::ortho(0.0f, static_cast<float>(framebufferWidth),
                                          0.0f, static_cast<float>(framebufferHeight));
    shaderChar.setMat4("projection", textProjection);
    charTexture.RenderText(shaderChar,stageNumText,textX, textY, 1.0f, glm::vec3(78.0/255.0f, 170.0/255.0f, 232.0f/255.0f));
}

void Game::UpdatePlaying(float dt){
    if(Input::IsJumpJustPressed()){
         audioManager.playSE("Jump");
    }
    
    if(Input::IsMenuJustPressed()){
        isPose = !isPose;
    }
    if(Input::IsKeyJustPressed(GLFW_KEY_E)){
        state = GameState::Editor;
    }
    if(Input::IsBecomeBlockJustPressed()){
        isBlocksSlect = !isBlocksSlect;
    }
    if(isPose){
        if(Input::IsJumpJustPressed()){
            state = GameState::StageSelect;
            isPose = false;
        }
        if(Input::IsBecomeBlockJustPressed()){
            state = GameState::Title;
            isPose = false;
        }
        // if(Input::IsBecomeBlockJustPressed()){
        //     ReroadStage();
        //     isPose = false;
        // }
        shader2D.use();
        //動画を描画
    // --- ループの外(初期化時)---
        Sprite2D movieBG(poseTextTexture->GetID(),
                        poseTextTexture->GetWidth(),
                        poseTextTexture->GetHeight());
        movieBG.SetHeightKeepAspect(1.0f, windowAspect);   // 高さ2.0 = 画面の高さいっぱい
        movieBG.SetPosition({ 0.0f, 0.0f });
        movieBG.Draw(shader2D);
        return;
    }

    shader.use();
    shader.setVec3("lightPos",lightPos);
    //カメラの移動
    //テクスチャをミックスする度合いを変更
    // trans = glm::rotate(trans, (float)glfwGetTime(), glm::vec3(0.0f, 0.0f, 1.0f));
    // 画面をクリアするときの背景色を設定（暗い青緑色）
    if(stageSelector.GetMaxStageIndex()==stageSelector.GetSelectedStageIndex()){
    glClearColor(50.0f/255.0f, 100/255.0, 255.0f/255.0, 1.0f);
    }else{
    glClearColor(101.0f/255.0f, 187.0f/255.0, 233.0f/255.0, 1.0f);
    }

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
        projection = glm::perspective(glm::radians(camera.Zoom), windowAspect, 0.1f, 100.0f);
        view = camera.GetViewMatrix();
        shader.setMat4("projection", projection);
        shader.setMat4("view",view);
        DrawLight();
        if(goalAnimationStep == 2){
            shader2D.use();
            Sprite2D goalMessage(goalTextTexture->GetID(),goalTextTexture->GetWidth(),goalTextTexture->GetHeight());
            goalMessage.SetHeightKeepAspect(0.5f, windowAspect);
            goalMessage.SetPosition({ 0.0f, 0.0f });
            goalMessage.Draw(shader2D);
        }
        irisTransition.Update(dt);
        irisTransition.Draw(framebufferWidth,framebufferHeight);
        if(!isGoalPrev){//ゴールアニメーション開始
            player.SetTexture(goalTexture->GetID());
            audioManager.stopBGM();
            audioManager.playSE("Clear");
            if (selectEndingBlock) player.SetPosition(selectEndingBlock->position);

            goalSequencer.After(1,[this]() { goalAnimationStep++;});

            goalSequencer.After(1.1f,[this]() { 
                goalAnimationStep++;
            });

            goalSequencer.After(2,[this]() { 
                irisTransition.Stop();
                irisTransition.Start(false,1);
            });
            
            goalSequencer.After(1,[this]() { 
                
                if(stageSelector.SetSelectedStageIndex(stageSelector.GetSelectedStageIndex()+1)){
                    ReroadStage();
                }else{
                    state = GameState::Ending;
                }
            });
        }
      
        isGoalPrev = isGoal;
        return;
    }
    // std::cout << stageSelector.GetSelectedStageIndex()<<std::endl;
    isGoalPrev = isGoal;
    if(isBlocksSlect){
        if(!isBlocksSlectPrev){
            audioManager.playSE("Big");
            blockWorld.DeleteBlockSelected(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale()),"Cube");
            // std::cout << "isBlockSelectPrev" << std::endl;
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
        glm::vec3 Down = {0.0,-1.0,0.0};
        glm::vec3 verticalAABBSize = {1.0,0.0,1.0};

        glm::vec3 movement(0.0f);
        //選択しているブロック座標
        glm::vec3 selectBlockPos = selectPlacedBlock->position;
        glm::vec3 selectBlockSize = selectPlacedBlock->objectSize;
        glm::vec3 selectBlockSizeHalf = selectBlockSize/2.0f;
        float blockMinSizeHalf = 0.5f;
        float aabbPadding = 0.95;
        //
        glm::vec3 selectBlockPosUp = selectBlockPos + (selectBlockSizeHalf  + blockMinSizeHalf) *Up;
        glm::vec3 selectBlockPosDown = selectBlockPos + (selectBlockSizeHalf  + blockMinSizeHalf) *Down;
        AABB UpBlockAABB,DownBlockAABB;
        //選択ブロックのaabb
        UpBlockAABB.Set(selectBlockPosUp,selectBlockSize*verticalAABBSize*aabbPadding);
        DownBlockAABB.Set(selectBlockPosDown,selectBlockSize*verticalAABBSize*aabbPadding);

        bool isUpBlock = blockWorld.CheckBlockSelectedAABB(UpBlockAABB);
        bool isDownBlock = blockWorld.CheckBlockSelectedAABB(DownBlockAABB);


        //ブロックの上か下にブロックがある場合は上下移動を優先する　
        // glm::vec3 isUpBlock = blockWorld.SnapToGrid(selectPlacedBlock->position+Up*selectPlacedBlock->objectSize,glm::vec3(1.0));
        // bool isUpBlock =  blockWorld.CheckBlockSelectedAABB()

        //ブロックの上か下にブロックがある場合は上下移動を優先する
        if(isUpBlock||isDownBlock){
            movement += Up*Input::GetJustMoveInput().y;
            if(!isUpBlock&&movement.y>0){//上にブロックがない場合は奥に
                movement.y = 0;
                movement += front*Input::GetJustMoveInput().y;
            }else if(!isDownBlock&&movement.y<0){//下にブロックがない場合は手前に移動できる
                
                movement.y = 0;
                movement += front*Input::GetJustMoveInput().y;
            }
        }else{
            movement += front*Input::GetJustMoveInput().y;
        }
        if(abs(Input::GetJustMoveInput().y)<abs(Input::GetJustMoveInput().x)){
            movement.y = 0;
            movement += right*Input::GetJustMoveInput().x;
        }
        
        //入力した移動先のaabbを感知
        glm::vec3 selectBlockPosMovement = selectBlockPos + (selectBlockSizeHalf  + blockMinSizeHalf) *movement;
        // std::cout << movement.x << " ";
        // std::cout << movement.y << " ";
        // std::cout << movement.z << std::endl;
        glm::vec3 movementSize = glm::vec3(1) - glm::abs(movement);
        AABB movementBlockAABB;
        movementBlockAABB.Set(selectBlockPosMovement,selectBlockSize*movementSize*aabbPadding);
        //移動方向にブロックがあるか
        auto hitBlocks = blockWorld.GetOverlappingBlocks(movementBlockAABB);
        PlacedBlock* PlacedBlockPrev = selectPlacedBlock;
        for (PlacedBlock* block : hitBlocks) {
            if (block->objectType!="Cube") continue;
            selectPlacedBlock= block;
        }

        if(PlacedBlockPrev!=selectPlacedBlock){
            audioManager.playSE("Select");
        }

        camera.Follow(selectPlacedBlock->position,dt);
        camera.FollowRotateSnap(selectPlacedBlock->position, dt);
        // camera.FollowRotate(selectPlacedBlock->position, 100.0,dt);
        isBlocksSlectPrev = true;
    }else{
         
        //自分以外のブロックに移動していた場合
        if(isBlocksSlectPrev){
            audioManager.playSE("Small");
            //移動地点のブロックを削除
            blockWorld.DeleteBlockSelected(player.GetPosition(),"Cube");
            if(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale())!=selectPlacedBlock->position){
                glm::vec3 selectBlockPos = selectPlacedBlock->position;
                glm::vec3 selectBlockSize = selectPlacedBlock->objectSize;
                blockWorld.DeleteBlockSelected(selectPlacedBlock->position,"Cube");
                blockWorld.PlaceBlock(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale()), "Cube", player.getCubemodeScale(), true);
                player.SetPosition(selectBlockPos); 
                player.SetScale(selectBlockSize);
            }
        }
        isBlocksSlectPrev = false;
        //カメラ関連
        camera.Follow(player.GetPosition(),dt);
        camera.FollowRotateSnap(player.GetPosition(), dt);
        
        if(!irisTransition.IsPlaying()){
            player.MoveWithCameraOrientation(camera,dt);
            player.JumpInput();
        }
    }
    blockWorld.DrawAll(shader,dt);
    if(isBlocksSlect) ShowCursol(selectPlacedBlock);
    //描画
    if (isBlocksSlect && selectPlacedBlock) {
        player.Draw(shader, selectPlacedBlock->position,dt);
    } else {
        player.Draw(shader, player.GetPosition(),dt);
    }
    player.TrunBlock(isBlocksSlect,blockWorld,dt);



    //カメラ反映
    projection = glm::perspective(glm::radians(camera.Zoom), windowAspect, 0.1f, 100.0f);
    view = camera.GetViewMatrix();
    shader.setMat4("projection", projection);
    shader.setMat4("view",view);
    DrawLight();

    irisTransition.Update(dt);
    irisTransition.Draw(framebufferWidth,framebufferHeight);

    if(player.GetPosition().y<-10.0f){
        ReroadStage();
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
    shader.setVec3("lightPos",lightPos);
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
    projection = glm::perspective(glm::radians(camera.Zoom), windowAspect, 0.1f, 100.0f);
    view = camera.GetViewMatrix();
    shader.setMat4("projection", projection);
    shader.setMat4("view",view);
    DrawLight();
}

void Game::DrawLight(){
    // directional light
        shader.setVec3("dirLight.direction", glm::vec3(-0.2f, -1.0f, -0.3f));
        shader.setVec3("dirLight.ambient", glm::vec3(0.9f, 0.9f, 0.9f));
        shader.setVec3("dirLight.diffuse", glm::vec3(0.4f, 0.4f, 0.4f));
        shader.setVec3("dirLight.specular", glm::vec3(0.5f, 0.5f, 0.5f));
        // point light 1
        shader.setVec3("pointLights[0].position", pointLightPositions[0]);
        shader.setVec3("pointLights[0].ambient", glm::vec3(0.05f, 0.05f, 0.05f));
        shader.setVec3("pointLights[0].diffuse", glm::vec3(0.8f, 0.8f, 0.8f));
        shader.setVec3("pointLights[0].specular", glm::vec3(1.0f, 1.0f, 1.0f));
        shader.setFloat("pointLights[0].constant", 1.0f);
        shader.setFloat("pointLights[0].linear", 0.09f);
        shader.setFloat("pointLights[0].quadratic", 0.032f);
        // point light 2
        shader.setVec3("pointLights[1].position", pointLightPositions[1]);
        shader.setVec3("pointLights[1].ambient", glm::vec3(0.05f, 0.05f, 0.05f));
        shader.setVec3("pointLights[1].diffuse", glm::vec3(0.8f, 0.8f, 0.8f));
        shader.setVec3("pointLights[1].specular", glm::vec3(1.0f, 1.0f, 1.0f));
        shader.setFloat("pointLights[1].constant", 1.0f);
        shader.setFloat("pointLights[1].linear", 0.09f);
        shader.setFloat("pointLights[1].quadratic", 0.032f);
        // point light 3
        shader.setVec3("pointLights[2].position", pointLightPositions[2]);
        shader.setVec3("pointLights[2].ambient", glm::vec3(0.05f, 0.05f, 0.05f));
        shader.setVec3("pointLights[2].diffuse", glm::vec3(0.8f, 0.8f, 0.8f));
        shader.setVec3("pointLights[2].specular", glm::vec3(1.0f, 1.0f, 1.0f));
        shader.setFloat("pointLights[2].constant", 1.0f);
        shader.setFloat("pointLights[2].linear", 0.09f);
        shader.setFloat("pointLights[2].quadratic", 0.032f);
        // point light 4
        shader.setVec3("pointLights[3].position", pointLightPositions[3]);
        shader.setVec3("pointLights[3].ambient", glm::vec3(0.05f, 0.05f, 0.05f));
        shader.setVec3("pointLights[3].diffuse", glm::vec3(0.8f, 0.8f, 0.8f));
        shader.setVec3("pointLights[3].specular", glm::vec3(1.0f, 1.0f, 1.0f));
        shader.setFloat("pointLights[3].constant", 1.0f);
        shader.setFloat("pointLights[3].linear", 0.09f);
        shader.setFloat("pointLights[3].quadratic", 0.032f);
        // spotLight
        shader.setVec3("spotLight.position", camera.Position);
        shader.setVec3("spotLight.direction", camera.Front);
        shader.setVec3("spotLight.ambient", glm::vec3(0.0f, 0.0f, 0.0f));
        shader.setVec3("spotLight.diffuse", glm::vec3(1.0f, 1.0f, 1.0f));
        shader.setVec3("spotLight.specular", glm::vec3(1.0f, 1.0f, 1.0f));
        shader.setFloat("spotLight.constant", 1.0f);
        shader.setFloat("spotLight.linear", 0.09f);
        shader.setFloat("spotLight.quadratic", 0.032f);
        shader.setFloat("spotLight.cutOff", glm::cos(glm::radians(12.5f)));
        shader.setFloat("spotLight.outerCutOff", glm::cos(glm::radians(15.0f)));
    shader.use();
    shader.setInt("isLightSource",1);
    shader.setVec3("viewPos",camera.Position); 
    lightCube->SetTranformPosition(lightPos);
    lightCube->SetScale(glm::vec3(0.2f));
    lightCube->Draw(shader);
    shader.setInt("isLightSource",0);
}  

 void Game::UpdateEnding(float dt){
    if(Input::IsBecomeBlockJustPressed()){
        state = GameState::Title;
    }
    shader2D.use();
    // 画面をクリアするときの背景色を設定（暗い青緑色）
    glClearColor(225.0f/255.0f, 225.0f/255.0, 0.0f/255.0, 1.0f);
    // 設定した色でカラーバッファ（画面）を実際に塗りつぶしてクリア
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glDepthMask(GL_FALSE); // 透過描画中は深度バッファへの書き込みを止める

    //動画を描画
   // --- ループの外(初期化時)---
    Sprite2D movieBG(EndingTextTexture->GetID(),
                    EndingTextTexture->GetWidth(),
                    EndingTextTexture->GetHeight());
    movieBG.SetHeightKeepAspect(1.0f, windowAspect);   // 高さ2.0 = 画面の高さいっぱい
    movieBG.SetPosition({ 0.0f, 0.0f });
    movieBG.Draw(shader2D);




    glDepthMask(GL_TRUE); // 透過描画中は深度バッファへの書き込みを止める
    irisTransition.Update(dt);
    irisTransition.Draw(framebufferWidth,framebufferHeight);
  
    shader.setMat4("projection", 1);
    shader.setMat4("view",1);

    irisTransition.Update(dt);
    irisTransition.Draw(framebufferWidth,framebufferHeight);
  
 }

void Game::FixcedUpdate(float delta_Time){
    static float accumulator = 0.0f;
    accumulator += delta_Time;
    const float fixedDeltaTime = 1.0f / 60.0f;
    while(accumulator >= fixedDeltaTime){
        // ここで状態の更新やプレイヤのUpdateを固定時間で行う
        if(state == GameState::Playing){
            if(!isBlocksSlect){
                player.UpdatePhysics(fixedDeltaTime);
            }
        }
        accumulator -= fixedDeltaTime;
    }
}


void Game::ReroadStage(){
    if(stageSelector.GetMaxStageIndex()==stageSelector.GetSelectedStageIndex()){
        audioManager.playBGM("../Sounds/LastStage.wav");   // ループ再生
    }else{
        audioManager.playBGM("../Sounds/Stage.wav");   // ループ再生
    }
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
    player.SetScale(glm::vec3 (1));
    isGoal = false;
    isBlocksSlect = false;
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
        {
            glm::vec3 movePos = player.GetPosition()+glm::vec3{0.0,0.5,0.0};
            player.SetPosition(movePos);
            camera.LookAt(player.GetPosition());
            break;
        }
        case 2:
            glm::vec3 movePos = player.GetPosition()+glm::vec3{0.0,0.5,0.0};
            player.SetPosition(movePos);
            camera.LookAt(player.GetPosition());
            break;
    }
}


void Game::ShowCursol(PlacedBlock* currentSelectBlock){
    float cursolSize = 0.05;
    float CursolSIzeHalf = cursolSize/2.0f;
    glm::vec3 c;
    float verticesTop[] = {
         1, 1, 0,
        -1, 1, 0,
         0, 1, 1,
         0, 1,-1 
    };
    glDisable(GL_DEPTH_TEST);
    

    glm::vec3 currentSelectBlockSize = currentSelectBlock->object->GetTransform().GetScale();
    glm::vec3 currentSelectBlockSizeHalf = currentSelectBlock->objectSize/2.0f;
    glm::vec3 currentSelectBlockPosition = currentSelectBlock->position;

    Cube LeftCursol(1.0,goalTexture->GetID());
    int cnt = 0;
    for(int i=0;i<std::size(verticesTop);i+=3){
        cnt++;
        glm::vec3 movePos = currentSelectBlockSizeHalf;
        movePos.x = movePos.x*verticesTop[i];
        movePos.y = movePos.y*verticesTop[i+1];
        movePos.z = movePos.z*verticesTop[i+2];

        glm::vec3 showPos = currentSelectBlockPosition + movePos;
        glm::vec3 showSize = glm::vec3(cursolSize);
        //表示方向と垂直の方向のサイズは下のブロックのまま
        if(abs(verticesTop[i])==1){
            showSize.z = currentSelectBlockSize.z+cursolSize;
        }
        if(abs(verticesTop[i+2])==1){
            showSize.x = currentSelectBlockSize.x+cursolSize;
        }
        LeftCursol.SetTranformPosition(showPos);
        LeftCursol.SetScale(showSize);
        LeftCursol.Draw(shader);
    }
    // std::cout <<sizeof(verticesTop) << std::endl;
    float verticesDown[] = {
         1, -1, 0,
        -1, -1, 0,
         0, -1, 1,
         0, -1,-1 
    };
    for(int i=0;i<std::size(verticesDown);i+=3){
        Cube LeftCursol(1.0,goalTexture->GetID());
        glm::vec3 movePos = currentSelectBlockSizeHalf;
        movePos.x = movePos.x*verticesDown[i];
        movePos.y = movePos.y*verticesDown[i+1];
        movePos.z = movePos.z*verticesDown[i+2];

        glm::vec3 showPos = currentSelectBlockPosition + movePos;
        glm::vec3 showSize = glm::vec3(cursolSize);
        //表示方向と垂直の方向のサイズは下のブロックのまま
        if(abs(verticesDown[i])==1){
            showSize.z = currentSelectBlockSize.z+cursolSize;
        }
        if(abs(verticesDown[i+2])==1){
            showSize.x = currentSelectBlockSize.x+cursolSize;
        }
        LeftCursol.SetTranformPosition(showPos);
        LeftCursol.SetScale(showSize);
        LeftCursol.Draw(shader);
    }

    float verticesColum[] = {
         1,  0, 1,
         1,  0,-1,
        -1,  0, 1,
        -1,  0,-1 
    };

    for(int i=0;i<std::size(verticesColum);i+=3){
        Cube LeftCursol(1.0,goalTexture->GetID());
        glm::vec3 movePos = currentSelectBlockSizeHalf;
        movePos.x = movePos.x*verticesColum[i];
        movePos.y = movePos.y*verticesColum[i+1];
        movePos.z = movePos.z*verticesColum[i+2];

        glm::vec3 showPos = currentSelectBlockPosition + movePos;
        glm::vec3 showSize = glm::vec3(cursolSize);
        //表示方向と垂直の方向のサイズは下のブロックのまま
        showSize.y = currentSelectBlockSize.y+cursolSize;
        LeftCursol.SetTranformPosition(showPos);
        LeftCursol.SetScale(showSize);
        LeftCursol.Draw(shader);
    }


     glEnable(GL_DEPTH_TEST);

}

void Game::ShowEye(PlacedBlock* currentSelectBlock,float deltaTime){
    
}