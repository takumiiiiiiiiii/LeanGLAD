#include "BlockWrold.h"
#include "Cube.h"
#include "Plane.h"


BlockWorld::BlockWorld(CollisionMesh& collisionMesh, float cubeSize)
    : collisionMesh(collisionMesh), cubeSize(cubeSize)
{
    
}

bool BlockWorld::LoadCubeStateFromFile(const std::string& filepath)
{
    try {
        const std::vector<ParsedBlockData> blockDataList =
            readBlockDataFromFile(filepath);
        std::cout << "読み込み成功: "
                  << blockDataList.size()
                  << " 個のオブジェクト\n";

        for (const auto& blockData : blockDataList) {
            PlacedBlock* block = SetObj(
                blockData.objectType,
                blockData.transform,
                blockData.isShown);
            block->specificData = blockData.specificData;
        }
        return true;
    }
    catch (const std::exception& e) {
        std::cerr << "ファイル読み込みエラー: "
                  << e.what() << "\n";
        return false;
    }
}

void BlockWorld::SetBlockTextures(const BlockTextures& inputTextures){
    textures = inputTextures;
}
 //ワールド座標をせる座標に
glm::vec3 BlockWorld::SnapToGrid(const glm::vec3& worldPos,const glm::vec3 gridScale)const{
    const glm::vec3 halfSize = gridScale * 0.5f;

    // ブロックの最小座標を求める
    glm::vec3 minPos = worldPos - halfSize;

    // 最小座標をグリッドにスナップ
    glm::vec3 snappedMin;
    snappedMin.x = std::round(minPos.x / cubeSize) * cubeSize;
    snappedMin.y = std::round(minPos.y / cubeSize) * cubeSize;
    snappedMin.z = std::round(minPos.z / cubeSize) * cubeSize;

    // 最小座標 + 半サイズ = 中心座標
    return snappedMin + halfSize;
};
//選択した座標にブロックが存在するか
bool BlockWorld::CheckBlockSelectedPos(const glm::vec3& Pos)const{
    //選択ポイントのAABBを作成(AABBのサイズ自体は極小)
    AABB selectAABB;
    selectAABB.Set(Pos,glm::vec3 (0.1,0.1,0.1));
    for(const auto& block:blocks){
        if(block.objectType != "Cube"){
            continue;
        }
        if(block.object->CheckEnter(selectAABB)){
            return true;
        }
    }
    return false;
}
bool BlockWorld::CheckBlockSelectedAABB(const AABB aabb)const{
    std::vector<PlacedBlock*> hits;

    for (auto& block : blocks)
    {
        if (!block.object)
            continue;
        if (block.objectType=="Goal")
            continue;
        if (block.objectType!="Cube")
            continue;
        if (block.object->CheckEnter(aabb))
            return true;
    }
    return false;
}
//選択したブロックを削除
bool BlockWorld::DeleteBlockSelected(
    const glm::vec3& Pos,
    const std::string& objectName)
{
    bool deleted = false;
    AABB selectAABB;
    selectAABB.Set(Pos,glm::vec3 (0.1,0.1,0.1));
    
    for (auto it = blocks.begin(); it != blocks.end();)
    {
        // 座標が一致しない場合
        if (!it->object->CheckEnter(selectAABB)) {
            ++it;
            continue;
        }
        // objectNameが指定されている場合は、その種類だけ削除
        if (!objectName.empty() && it->objectType != objectName) {
            ++it;
            continue;
        }
        if (it->objectType == "Cube" ||
            it->objectType == "Wall" ||
            it->objectType == "wall")
        {
            if (auto* cubePtr = dynamic_cast<Cube*>(it->object.get())) {
                if (!collisionMesh.removeCubeById(cubePtr->GetCubeId())) {
                    std::cerr << "警告: Cube ID による削除に失敗しました\n";
                }
            }
        }
        else if (it->objectType == "Plane")
        {
            collisionMesh.removeTrianglesForObject(it->object.get());
        }

        it = blocks.erase(it);
        deleted = true;

        // 名前指定時は1個だけ削除
        if (!objectName.empty()) {
            break;
        }
    }

    return deleted;
}

 PlacedBlock*  BlockWorld::GetBlockSelected(const glm::vec3& Pos){
    //選択ポイントのAABBを作成(AABBのサイズ自体は極小)
    AABB selectAABB;
    selectAABB.Set(Pos,glm::vec3 (0.1,0.1,0.1));
    for (auto& block : blocks)
    {
        if (block.object->CheckEnter(selectAABB))
        {
            return &block;
        }
    }
    return nullptr;
 }

 bool BlockWorld::DeleteAllBlocks(){
    blocks.clear();
    collisionMesh.removeTrianglesEverything();
    return true;
 }

bool BlockWorld::IsOccupied(const glm::vec3& worldPos) const
{
    // キューブサイズの1割程度を許容誤差として、同じセルへの重複配置を防ぐ
    const float epsilon = cubeSize * 0.1f;
    for (const auto& block : blocks)
    {
        if (glm::distance(block.transform.GetPosition(), worldPos) < epsilon)
            return true;
    }
    return false;
}

// ...existing code...

 PlacedBlock*  BlockWorld::PlaceBlock(
    const std::string& objectType,
    const Transform& transform,
    bool isShown)
{
    Transform placedTransform = transform;
    const glm::vec3 snappedPosition = SnapToGrid(
        transform.GetPosition(), transform.GetScale());

    if (IsOccupied(snappedPosition))
        return nullptr;

    placedTransform.SetPosition(snappedPosition);
    return SetObj(objectType, placedTransform, isShown);

}



bool BlockWorld::SaveToFile(const std::string& filepath,const std::string& filename) const
{
   std::ofstream ofs;

    // 失敗時に例外を投げるよう設定 (failbit / badbit)
    ofs.exceptions(std::ofstream::failbit | std::ofstream::badbit);
 
    try {
        // trunc: 既存内容を上書き。追記したい場合は std::ios::app を使う
        ofs.open(filepath, std::ios::out | std::ios::trunc);
 
        ofs << std::fixed << std::setprecision(6);
        ordered_json jsonData;
        // オブジェクト配列
        jsonData["objects"] = json::array();
        // 拡張フォーマット: x,y,z,objectType,size
        for (const auto& p : blocks)
        {

            const glm::vec3 objPos = p.transform.GetPosition();
            const glm::vec3 objRot = p.transform.GetRotation();
            const glm::vec3 objSize = p.transform.GetScale();

            ordered_json objJson;
            objJson["type"] = p.objectType;
            objJson["position"] = {objPos.x, objPos.y, objPos.z};
            objJson["rotation"] = {objRot.x, objRot.y, objRot.z};
            objJson["size"] = {objSize.x, objSize.y, objSize.z};
            objJson["isShown"] = p.isShown;
            objJson["properties"] = ordered_json::object();
            //子オブジェクト
            // objJson["children"] = json::array();
            // for(const auto& child : p.children){
            //     ordered_json childJson;
            //     childJson["position"] = {child.position.x, child.position.y, child.position.z};
            //     childJson["size"] = {child.size.x, child.size.y, child.size.z};
            //     childJson["isShown"] = child.isShown;
            //     objJson["children"].push_back(childJson);
            // }
            if (const auto* normalData =
                std::get_if<NormalBlockData>(&p.specificData)) {
                objJson["properties"]["specificData"] = {
                    {"type", "NormalBlockData"},
                    {"groupID", normalData->groupID}
                };
            } else if (const auto* combinationData =
                std::get_if<CombinationBlockData>(&p.specificData)) {
                objJson["properties"]["specificData"] = {
                    {"type", "CombinationBlockData"},
                    {"groupIDs", combinationData->groupIDs}
                };
            }
            jsonData["objects"].push_back(objJson);

        }
        ofs << jsonData.dump(4) << "\n";
        ofs.close();
        std::cout << "書き込み成功: " << filepath << " (" << blocks.size() << " 件)\n";
    }
    catch (const std::ios_base::failure& e) {
        // open/write/close いずれかで発生したI/Oエラー
        std::cerr << "ファイル操作エラー: " << e.what()
                  << " (path: " << filepath << ")\n";
        throw; // 呼び出し元にも通知したい場合は再送出。不要ならここで握りつぶしてもよい
    }
    catch (const std::exception& e) {
        std::cerr << "予期しないエラー: " << e.what() << "\n";
        throw;
    }
    return true;
}



// 拡張フォーマット: "x,y,z,objectType,size" をパースする
BlockWorld::ParsedBlockData BlockWorld::parseBlockLine(const std::string& line, std::size_t lineNumber) const{
    std::stringstream ss(line);
    std::string token;
    std::vector<std::string> tokens;
 
    while (std::getline(ss, token, ',')) {
        // 前後の空白を削除
        token.erase(0, token.find_first_not_of(" \t"));
        token.erase(token.find_last_not_of(" \t") + 1);
        tokens.push_back(token);
    }

    if (tokens.size() != expectedColumnCount) {
        throw std::runtime_error(
            "列数が不正です (行 " + std::to_string(lineNumber) +
            ", 期待値: " + std::to_string(expectedColumnCount) +
            ", 実際: " + std::to_string(tokens.size()) + ")");
    }
 
    try {
        // objectType（文字列）
        std::string objectType = tokens[0];
        // x, y, z をパース
        std::size_t pos;
        float x = std::stof(tokens[1], &pos);
        if (pos != tokens[1].size()) {
            throw std::invalid_argument("余分な文字が含まれています");
        }
        float y = std::stof(tokens[2], &pos);
        if (pos != tokens[2].size()) {
            throw std::invalid_argument("余分な文字が含まれています");
        }
        float z = std::stof(tokens[3], &pos);
        if (pos != tokens[3].size()) {
            throw std::invalid_argument("余分な文字が含まれています");
        }
        
        // size をパース
        float sizeX = std::stof(tokens[4], &pos);
        if (pos != tokens[4].size()) {
            throw std::invalid_argument("余分な文字が含まれています");
        }

        float sizeY = std::stof(tokens[5], &pos);
        if (pos != tokens[5].size()) {
            throw std::invalid_argument("余分な文字が含まれています");
        }

        float sizeZ = std::stof(tokens[6], &pos);
        if (pos != tokens[6].size()) {
            throw std::invalid_argument("余分な文字が含まれています");
        }
        // isShown をパース
        bool isShown = true; // デフォルト値
        std::string isShownStr = tokens[7];
        if (isShownStr == "true" || isShownStr == "1") {
            isShown = true;
        } else if (isShownStr == "false" || isShownStr == "0") {
            isShown = false;
        } else {
            throw std::invalid_argument("isShown は true/false または 1/0 で指定してください");
        }
        Transform transform;
        transform.SetPosition(glm::vec3{x, y, z});
        transform.SetScale(glm::vec3{sizeX, sizeY, sizeZ});
        return ParsedBlockData{ objectType, transform, isShown };
    }
    catch (const std::invalid_argument& e) {
        throw std::runtime_error(
            "数値として解釈できません (行 " + std::to_string(lineNumber) + ": " + std::string(e.what()) + ")");
    }
    catch (const std::out_of_range& e) {
        throw std::runtime_error(
            "値が範囲を超えています (行 " + std::to_string(lineNumber) + ")");
    }
}



// 拡張フォーマット "x,y,z,objectType,size" をファイルから読み込む
std::vector<BlockWorld::ParsedBlockData> BlockWorld::readBlockDataFromFile(const std::string& filepath) const {
    json data;
    std::vector<ParsedBlockData> blockData;
    std::ifstream ifs(filepath);
    if (!ifs.is_open()) {
        throw std::runtime_error(
            "ファイルを開けません: " + filepath + " (" + std::strerror(errno) + ")");
    }
    ifs >> data;

    // オブジェクトを順番に読み込む
    for (const auto& obj : data["objects"])
    {
        // typeを取得
        std::string type = obj.at("type").get<std::string>();
        //transformのposition,rotation,scaleを取得
        const glm::vec3 position(
            obj["position"][0].get<float>(),
            obj["position"][1].get<float>(),
            obj["position"][2].get<float>()
        );

        const glm::vec3 size(
            obj["size"][0].get<float>(),
            obj["size"][1].get<float>(),
            obj["size"][2].get<float>()
        );
        glm::vec3 rotation(0.0f);
        if (obj.contains("rotation")) {
            rotation = glm::vec3(
                obj["rotation"][0].get<float>(),
                obj["rotation"][1].get<float>(),
                obj["rotation"][2].get<float>()
            );
        }
        bool isShown = obj.at("isShown").get<bool>();
        Transform transform;
        transform.SetPosition(position);
        transform.SetRotation(rotation);
        transform.SetScale(size);
        blockData.push_back({ type, transform, isShown });
        // specificDataの処理
        if (obj.contains("properties") &&
            obj["properties"].is_object() &&
            obj["properties"].contains("specificData")) {
            const auto& specificDataJson = obj["properties"]["specificData"];
            const std::string specificDataType =
                specificDataJson.at("type").get<std::string>();

            if (specificDataType == "NormalBlockData") {
                blockData.back().specificData = NormalBlockData{
                    specificDataJson.at("groupID").get<int>()
                };
            } else if (specificDataType == "CombinationBlockData") {
                blockData.back().specificData = CombinationBlockData{
                    specificDataJson.at("groupIDs").get<std::vector<int>>()
                };
            } else {
                throw std::runtime_error(
                    "未対応のspecificData型です: " + specificDataType);
            }
        } else if (type == "CombinationBlock" && obj.contains("groupIDs")) {
            blockData.back().specificData = CombinationBlockData{
                obj.at("groupIDs").get<std::vector<int>>()
            };
        }

        if (type == "CombinationBlock") {
            std::cerr << "警告: CombinationBlock は現在未対応です。無視されます。\n";
        }

        // // オブジェクトの種類によって生成処理を分岐
        // if (type == "MovingPlatform")
        // {
        //     auto properties = obj["properties"];

        //     glm::vec3 start(
        //         properties["start"][0],
        //         properties["start"][1],
        //         properties["start"][2]
        //     );

        //     glm::vec3 end(
        //         properties["end"][0],
        //         properties["end"][1],
        //         properties["end"][2]
        //     );

        //     float speed = properties["speed"];

        //     // MovingPlatformを生成する処理
        // }
    }
    return blockData;
}




 PlacedBlock*  BlockWorld::SetObj(
    const std::string& objectType,const Transform& transform,bool isShown){
    std::unique_ptr<Object> newObject;

    if (objectType == "Cube") {
        auto cube = std::make_unique<Cube>(
            1.0, textures.cube);
        cube->GetTransform() = transform;
        cube->RegisterCollisionAndStoreIndices(collisionMesh);
        newObject = std::move(cube);
    }
    else if (objectType == "Wall" ||
                objectType == "wall") {
        auto wall = std::make_unique<Cube>(
            1.0, textures.wall);
        wall->GetTransform() = transform;
        wall->RegisterCollisionAndStoreIndices(collisionMesh);

        newObject = std::move(wall);
    }
    else if (objectType == "Plane") {
        auto plane = std::make_unique<Plane>(
            1.0,Transform(),textures.ground);
        plane->GetTransform() = transform;
        plane->RegisterCollision(collisionMesh);
        newObject = std::move(plane);
    }
    else if(objectType == "Goal"){
        auto GoalObj = std::make_unique<Goal>(1.0, textures.goal); 
        GoalObj->GetTransform() = transform;
        newObject = std::move(GoalObj);
    }
    else {
        std::cerr << "警告: 未対応のオブジェクト種類です: "
                    << objectType << "\n";
    }

    blocks.push_back(PlacedBlock{
        objectType,
        transform,
        std::move(newObject),
        isShown
    });
    return &blocks.back();
}
void BlockWorld:: DrawAll(Shader& shader,float deltaTime)
{
    for (auto& block : blocks)
    {
        if (!block.isShown) continue; // 描画フラグがfalseの場合はスキップ
        if (!block.object) continue; // objectがnullptrの場合はスキップ
        block.object->Draw(shader);
        block.object->Update(deltaTime);
    }
}

ObjectEvent BlockWorld::CheckEnter(
    const AABB& playerAABB,
    PlacedBlock** hitBlock){
    if (hitBlock != nullptr) {
        *hitBlock = nullptr;
    }

    for (auto& block : blocks)
    {
        if (!block.isShown) continue; // 描画フラグがfalseの場合はスキップ
        if (!block.object) continue; // objectがnullptrの場合はスキップ
        if(block.object->CheckEnter(playerAABB)){
            if (hitBlock != nullptr) {
                *hitBlock = &block;
            }

            ObjectEvent event = block.object->OnPlayerEnter();
            if(event == ObjectEvent::GoalReached){
                std::cout << "ゴールに到達しました！" << std::endl;
            }
            return event;
        }
    }
    return ObjectEvent::None;
}

    //入力AABBにあたっている全てのオブジェクトを取得
// BlockWrold.cpp
std::vector<PlacedBlock*> BlockWorld::GetOverlappingBlocks(
    const AABB& playerAABB)
{
    std::vector<PlacedBlock*> hits;

    for (auto& block : blocks)
    {
        if (!block.object)
            continue;
        if (block.objectType=="Goal")
            continue;
        if (block.object->CheckEnter(playerAABB))
            hits.push_back(&block);
    }

    return hits;
}

// void RegisterChildObject(const std::vector<ParsedCubeData>& childData,)
// {
//     for(const auto& child : childData){
//         ordered_json childJson;
//         childJson["position"] = {child.position.x, child.position.y, child.position.z};
//         childJson["size"] = {child.size.x, child.size.y, child.size.z};
//         childJson["isShown"] = child.isShown;
//         objJson["children"].push_back(childJson);
//     }
// }