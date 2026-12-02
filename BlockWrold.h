#pragma once
#include <vector>
#include <memory>
#include <variant>
#include <glm/glm.hpp>
#include "Entity/Transform.h"
#include "Shapes/Cube.h"
#include "Shapes/Plane.h"
#include "Entity/Goal.h"
#include "Collision/CollisionMesh.h"
#include "Entity/Object.h"
#include <nlohmann/json.hpp>
#include <fstream>
#include <sstream>
#include <iostream>
class Shader;
class Object;
using json = nlohmann::json;
using ordered_json = nlohmann::ordered_json;
// 配置済みブロック1個分の情報(Transform、種類、Objectの実体をまとめて保持)
struct NormalBlockData{
    int groupID;
};
struct CombinationBlockData{
    std::vector<int> groupIDs;
};

using ObjectSpecificData =
    std::variant<std::monostate,NormalBlockData,CombinationBlockData>;

struct ParsedCubeData {
    glm::vec3 position;
    glm::vec3 size;
    bool isShown = true;
};
struct PlacedBlock {
    std::string objectType;
    Transform transform;
    std::unique_ptr<Object> object;
    bool isShown;
    ObjectSpecificData specificData;
    std::vector<ParsedCubeData> children;
};


struct BlockTextures
{
    GLuint cube = 0;
    GLuint wall = 0;
    GLuint goal = 0;
    GLuint ground = 0;
    GLuint ice = 0;
    
};


class BlockWorld
{
public:
    explicit BlockWorld(CollisionMesh& collisionMesh, float cubeSize = 1.0f);
    //ファイルからステージ情報を読み込む
    bool LoadCubeStateFromFile(const std::string& filepath);
    void SetBlockTextures(const BlockTextures& textures);
    // Transformで指定した位置・回転・スケールでオブジェクトを配置する
    // @param objectType オブジェクト種類（"Cube"、"Plane"など）
    // @param transform オブジェクトの位置・回転・スケール
    // @param isShown 描画するかどうかのフラグ（デフォルト: true）
    PlacedBlock*  PlaceBlock(
        const std::string& objectType = "Cube",
        const Transform& transform = Transform(),
        bool isShown = true
    );

    void DrawAll(Shader& shader,float deltaTime);
    ObjectEvent CheckEnter(
        const AABB& playerAABB,
        PlacedBlock** hitBlock = nullptr);

    //ワールド座標をセル座標に
    glm::vec3 SnapToGrid(const glm::vec3& worldPos,const glm::vec3 gridScale)const;
    //選択した座標にブロックが存在するか
    bool CheckBlockSelectedPos(const glm::vec3& Pos)const;
    bool CheckBlockSelectedAABB(const AABB aabb)const;
    //座標のブロックを削除
    bool DeleteBlockSelected(const glm::vec3& Pos,const std::string& objectName);
    //全てのブロックを削除
    bool DeleteAllBlocks();
    //座標のブロックを取得
    PlacedBlock* GetBlockSelected(const glm::vec3& Pos);
    //ファイルにブロックを収納
    bool SaveToFile(const std::string& filepath,const std::string& filename) const;
    //キューブのサイズを取得
    float Getcubesize() {return cubeSize;};
    
    // 拡張フォーマット: "x,y,z,objectType,size" をパースする
    struct ParsedBlockData {
        std::string objectType;
        Transform transform;
        bool isShown = true;
        ObjectSpecificData specificData;
    };
    ParsedBlockData parseBlockLine(const std::string& line, std::size_t lineNumber) const;
    std::vector<ParsedBlockData> readBlockDataFromFile(const std::string& filepath) const;


    //入力AABBにあたっている全てのオブジェクトを取得
    std::vector<PlacedBlock*> GetOverlappingBlocks(const AABB& playerAABB);
private:
    PlacedBlock*  SetObj(const std::string& objectType,const Transform& transform,bool isShown);
    bool IsOccupied(const glm::vec3& worldPos) const;
    //子オブジェクトを登録する
    void RegisterChildObject(const std::vector<ParsedCubeData>& childData);
    //ファイルの処理
    CollisionMesh& collisionMesh;
    float cubeSize;
    std::vector<PlacedBlock> blocks;
    GLuint cubeTexture = 0;
    GLuint wallTexture = 0;
    //使用するテクスチャ
    BlockTextures textures;
    //ファイルの列数
    int expectedColumnCount = 8; // PlacedBlockの列数: x, y, z, objectType, size, isShown
};