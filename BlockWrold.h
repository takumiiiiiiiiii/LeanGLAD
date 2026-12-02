#pragma once

#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>
#include <variant>

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>

#include "Collision/CollisionMesh.h"
#include "Entity/Goal.h"
#include "Entity/Object.h"
#include "Entity/Transform.h"
#include "Shapes/Cube.h"
#include "Shapes/Plane.h"

class Shader;
class Object;

using json = nlohmann::json;
using ordered_json = nlohmann::ordered_json;

// ================================
// ブロックデータ定義
// ================================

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

// 拡張フォーマット: "x,y,z,objectType,size" をパースする
struct ParsedBlockData {
    std::string objectType;
    Transform transform;
    bool isShown = true;
    ObjectSpecificData specificData;
    std::vector<ParsedCubeData> children;
};

// 配置済みブロック1個分の情報(Transform、種類、Objectの実体をまとめて保持)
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
    // ================================
    // 初期化・設定処理
    // ================================

    explicit BlockWorld(CollisionMesh& collisionMesh, float cubeSize = 1.0f);
    void SetBlockTextures(const BlockTextures& textures);

    // ================================
    // ブロック配置・描画・衝突判定
    // ================================

    // Transformで指定した位置・回転・スケールでオブジェクトを配置する
    // @param objectType オブジェクト種類（"Cube"、"Plane"など）
    // @param transform オブジェクトの位置・回転・スケール
    // @param isShown 描画するかどうかのフラグ（デフォルト: true）
    PlacedBlock*  PlaceBlock(
        const std::string& objectType = "Cube",
        const Transform& transform = Transform(),
        bool isShown = true
    );
    PlacedBlock* SetCubeGroup(const ParsedBlockData& blockData);

    void DrawAll(Shader& shader, float deltaTime);

    ObjectEvent CheckEnter(
        const AABB& playerAABB,
        PlacedBlock** hitBlock = nullptr
    );

    //入力AABBにあたっている全てのオブジェクトを取得
    std::vector<PlacedBlock*> GetOverlappingBlocks(const AABB& playerAABB);

    // ================================
    // グリッド・ブロック選択処理
    // ================================

    //ワールド座標をセル座標に
    glm::vec3 SnapToGrid(const glm::vec3& worldPos,const glm::vec3 gridScale)const;
    //選択した座標にブロックが存在するか
    bool CheckBlockSelectedPos(const glm::vec3& Pos)const;
    bool CheckBlockSelectedAABB(const AABB aabb)const;

    //座標のブロックを取得
    PlacedBlock* GetBlockSelected(const glm::vec3& Pos);

    //座標のブロックを削除
    bool DeleteBlockSelected(const glm::vec3& Pos,const std::string& objectName);

    //全てのブロックを削除
    bool DeleteAllBlocks();

    // ================================
    // ファイル入出力
    // ================================

    //ファイルからステージ情報を読み込む
    bool LoadCubeStateFromFile(const std::string& filepath);

    //ファイルにブロックを収納
    bool SaveToFile(const std::string& filepath,const std::string& filename) const;

    std::vector<ParsedBlockData> readBlockDataFromFile(const std::string& filepath) const;

private:
    // ================================
    // 内部処理
    // ================================
    PlacedBlock* SetObj(const std::string& objectType,const Transform& transform,bool isShown);
    bool IsOccupied(const glm::vec3& worldPos) const;

    //子オブジェクトを登録する
    void RegisterChildObject(const std::vector<ParsedCubeData>& childData);

    // ================================
    // メンバ変数
    // ================================

    //ファイルの処理
    CollisionMesh& collisionMesh;
    float cubeSize;
    std::vector<PlacedBlock> blocks;
    //使用するテクスチャ
    BlockTextures textures;
};