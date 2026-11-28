// #include "PlayerBlockSelect.h"
// #include "global.h"

// PlayerBlockSelect::PlayerBlockSelect(){
    
// }

// void PlayerBlockSelect::SelectBlock(){
//     isGoalPrev = isGoal;
//     if(isBlocksSlect){
//         if(!isBlocksSlectPrev){
//             audioManager.playSE("Big");
//             blockWorld.DeleteBlockSelected(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale()),"Cube");
//             // std::cout << "isBlockSelectPrev" << std::endl;
//             selectPlacedBlock = blockWorld.PlaceBlock(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale()), "Cube", player.getCubemodeScale(), false);
//         }
//         //カメラの前方向ベクトルを取得し、y成分を0にして水平移動のみを考慮
//         glm::vec3 front = camera.Front;
//         front.y = 0;

//         glm::vec3 right = camera.Right;
//         right = glm::normalize(right);
//         //4方向にする
//         if(abs(right.x)>=abs(right.z)){
//             right.z=0;
//         } else{
//             right.x=0;
//         }
//         right = glm::sign(right);

//         glm::vec3 cameraUp = camera.Up;

//         glm::vec3 movement(0.0f);
//         //選択しているブロック座標
//         glm::vec3 selectBlockPos = selectPlacedBlock->position;
//         glm::vec3 selectBlockSize = selectPlacedBlock->objectSize;
//         glm::vec3 selectBlockSizeHalf = selectBlockSize/2.0f;
//         float blockMinSizeHalf = 0.5f;
//         float aabbPadding = 0.95;
//         //
//         glm::vec3 selectBlockPosUp = selectBlockPos + (selectBlockSizeHalf  + blockMinSizeHalf) * Vector3Constants::Up;
//         glm::vec3 selectBlockPosDown = selectBlockPos + (selectBlockSizeHalf  + blockMinSizeHalf) * Vector3Constants::Down;
//         AABB UpBlockAABB,DownBlockAABB;
//         //選択ブロックのaabb
//         UpBlockAABB.Set(selectBlockPosUp,selectBlockSize * Vector3Constants::HorizontalAABBSize * aabbPadding);
//         DownBlockAABB.Set(selectBlockPosDown,selectBlockSize * Vector3Constants::HorizontalAABBSize * aabbPadding);

//         bool isUpBlock = blockWorld.CheckBlockSelectedAABB(UpBlockAABB);
//         bool isDownBlock = blockWorld.CheckBlockSelectedAABB(DownBlockAABB);


//         //ブロックの上か下にブロックがある場合は上下移動を優先する　
//         // glm::vec3 isUpBlock = blockWorld.SnapToGrid(selectPlacedBlock->position+Up*selectPlacedBlock->objectSize,glm::vec3(1.0));
//         // bool isUpBlock =  blockWorld.CheckBlockSelectedAABB()

//         //ブロックの上か下にブロックがある場合は上下移動を優先する
//         if(isUpBlock||isDownBlock){
//             movement += Vector3Constants::Up * Input::GetJustMoveInput().y;
//             if(!isUpBlock&&movement.y>0){//上にブロックがない場合は奥に
//                 movement.y = 0;
//                 movement += front*Input::GetJustMoveInput().y;
//             }else if(!isDownBlock&&movement.y<0){//下にブロックがない場合は手前に移動できる
                
//                 movement.y = 0;
//                 movement += front*Input::GetJustMoveInput().y;
//             }
//         }else{
//             movement += front*Input::GetJustMoveInput().y;
//         }
//         if(abs(Input::GetJustMoveInput().y)<abs(Input::GetJustMoveInput().x)){
//             movement.y = 0;
//             movement += right*Input::GetJustMoveInput().x;
//         }
        
//         //入力した移動先のaabbを感知
//         glm::vec3 selectBlockPosMovement = selectBlockPos + (selectBlockSizeHalf  + blockMinSizeHalf) *movement;
//         // std::cout << movement.x << " ";
//         // std::cout << movement.y << " ";
//         // std::cout << movement.z << std::endl;
//         glm::vec3 movementSize = glm::vec3(1) - glm::abs(movement);
//         AABB movementBlockAABB;
//         movementBlockAABB.Set(selectBlockPosMovement,selectBlockSize*movementSize*aabbPadding);
//         //移動方向にブロックがあるか
//         auto hitBlocks = blockWorld.GetOverlappingBlocks(movementBlockAABB);
//         PlacedBlock* PlacedBlockPrev = selectPlacedBlock;
//         for (PlacedBlock* block : hitBlocks) {
//             if (block->objectType!="Cube") continue;
//             selectPlacedBlock= block;
//         }

//         if(PlacedBlockPrev!=selectPlacedBlock){
//             audioManager.playSE("Select");
//         }

//         camera.Follow(selectPlacedBlock->position,dt);
//         camera.FollowRotateSnap(selectPlacedBlock->position, dt);
//         // camera.FollowRotate(selectPlacedBlock->position, 100.0,dt);
//         isBlocksSlectPrev = true;
//     }else{
         
//         //自分以外のブロックに移動していた場合
//         if(isBlocksSlectPrev){
//             audioManager.playSE("Small");
//             //移動地点のブロックを削除
//             blockWorld.DeleteBlockSelected(player.GetPosition(),"Cube");
//             if(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale())!=selectPlacedBlock->position){
//                 glm::vec3 selectBlockPos = selectPlacedBlock->position;
//                 glm::vec3 selectBlockSize = selectPlacedBlock->objectSize;
//                 blockWorld.DeleteBlockSelected(selectPlacedBlock->position,"Cube");
//                 blockWorld.PlaceBlock(blockWorld.SnapToGrid(player.GetPosition(),player.getCubemodeScale()), "Cube", player.getCubemodeScale(), true);
//                 player.SetPosition(selectBlockPos); 
//                 player.SetScale(selectBlockSize);
//             }
//         }
//         isBlocksSlectPrev = false;
//         //カメラ関連
//         camera.Follow(player.GetPosition(),dt);
//         camera.FollowRotateSnap(player.GetPosition(), dt);
        
//         if(!irisTransition.IsPlaying()){
//             player.MoveWithCameraOrientation(camera,dt);
//             player.JumpInput();
//         }
//     }
// }