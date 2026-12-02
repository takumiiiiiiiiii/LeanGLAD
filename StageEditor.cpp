#include "StageEditor.h"

StageEditor::StageEditor()
    : selectBlock(nullptr),
      currentTypeIndex(0),
      currentStateIndex(0),
      value(1)
    {
    // コンストラクタの実装（必要に応じて）
    currentTypeIndex = 0;
    currentStateIndex = 0;

}
void StageEditor::UpdateEditor(float dt) {
    // ImGuiのデバッグウィンドウを表示
    ImGui::Begin("Debug");
    ImGui::Combo("Editor State", &currentStateIndex, editorStates, IM_ARRAYSIZE(editorStates));
    if(editorStates[currentStateIndex]==std::string("Place")){
         ImGui::Combo("Object Type", &currentTypeIndex, objectTypes, IM_ARRAYSIZE(objectTypes));
    }
    if(editorStates[currentStateIndex]==std::string("Select")){
         if (selectBlock != nullptr) {
            glm::vec3 selectObjPos = selectBlock->transform.GetPosition();
            glm::vec3 selectObjsize = selectBlock->transform.GetScale();
            ImGui::InputFloat3("Position", &selectObjPos.x);
            ImGui::InputFloat3("Scale", &selectObjsize.x);
            if(selectBlock!=nullptr){
                selectBlock->transform.SetPosition(selectObjPos);
                selectBlock->transform.SetScale(selectObjsize);
                selectBlock->object->GetTransform() = selectBlock->transform;
            }
            auto& specificData = selectBlock->specificData;

            if (std::holds_alternative<std::monostate>(specificData)) {
                if (ImGui::Button("Add Normal data")) {
                    specificData = NormalBlockData{0};
                }
                ImGui::SameLine();
                if (ImGui::Button("Add Combination data")) {
                    specificData = CombinationBlockData{};
                }
            }

            if (auto* data = std::get_if<NormalBlockData>(&specificData)) {
                ImGui::InputInt("Group ID", &data->groupID);
                if (ImGui::Button("Remove specific data")) {
                    specificData = std::monostate{};
                }
            } else if (auto* data = std::get_if<CombinationBlockData>(&specificData)) {
                for (std::size_t i = 0; i < data->groupIDs.size();) {
                    ImGui::PushID(static_cast<int>(i));
                    ImGui::InputInt("Group ID", &data->groupIDs[i]);
                    ImGui::SameLine();

                    if (ImGui::Button("Delete")) {
                        data->groupIDs.erase(data->groupIDs.begin() + i);
                        ImGui::PopID();
                        continue;
                    }

                    ImGui::PopID();
                    ++i;
                }

                if (ImGui::Button("Add Group ID")) {
                    data->groupIDs.push_back(0);
                }
                if (ImGui::Button("Remove specific data")) {
                    specificData = std::monostate{};
                }
            }
        } else {
            ImGui::Text("No block selected");
        }
    }
    
    ImGui::InputFloat3("Value", &value.x);
    ImGui::Text("Selected: %s", objectTypes[currentTypeIndex]);
    ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
    ImGui::End();
}


void StageEditor::RemoveBlockByMouse(CollisionMesh& collisionmesh, BlockWorld& blockWorld, const glm::mat4& view, const glm::mat4& projection){
     if (ImGui::GetIO().WantCaptureMouse ||
        !Input::IsMouseButtonJustPressed(GLFW_MOUSE_BUTTON_LEFT))
    {
        return;
    }
    if (editorStates[currentStateIndex] != std::string("Remove"))
    {
        return;
    }
    RayCrossInformation cross;
    cross = GetClickedWorldPosInformation(collisionmesh,view,projection);
    
    if(cross.ishit){
        const glm::vec3 deletePos = cross.hitPos - cross.normal * 0.001f;
        std::cout << "delete result="
                    << blockWorld.DeleteBlockSelected(deletePos,"") << std::endl;
    }
    
}

void StageEditor::PlaceBlockByMouse(CollisionMesh& collisionmesh, BlockWorld& blockWorld, const glm::mat4& view, const glm::mat4& projection) {
    if (ImGui::GetIO().WantCaptureMouse ||
        !Input::IsMouseButtonJustPressed(GLFW_MOUSE_BUTTON_LEFT))
    {
        return;
    }
    if (editorStates[currentStateIndex] != std::string("Place"))
    {
        return;
    }
    RayCrossInformation cross;
    cross = GetClickedWorldPosInformation(collisionmesh,view,projection);
    if(cross.ishit){
        glm::vec3 placePos = cross.hitPos + cross.normal * 0.5f;
        Transform transform;
        transform.SetPosition(placePos);
        transform.SetScale(value);
        blockWorld.PlaceBlock(objectTypes[currentTypeIndex], transform, true);
    }
    
}

void StageEditor::SelectBlockByMouse(CollisionMesh& collisionmesh, BlockWorld& blockWorld, const glm::mat4& view, const glm::mat4& projection){
    if (ImGui::GetIO().WantCaptureMouse ||
        !Input::IsMouseButtonJustPressed(GLFW_MOUSE_BUTTON_LEFT))
    {
        return;
    }
     if (editorStates[currentStateIndex] != std::string("Select"))
    {
        return;
    }
    RayCrossInformation cross;
    cross = GetClickedWorldPosInformation(collisionmesh,view,projection);
    if(cross.ishit){
        selectBlock = blockWorld.GetBlockSelected(cross.hitPos);
        if(selectBlock!=nullptr){
            std::cout<<"select"<<std::endl;
            // selectBlock->object->GetTransform().SetPosition(
            //     selectBlock->transform.GetPosition());
        }else{
            std::cout<<"cantselect"<<std::endl;
        }
    }

}

//クリックした位置のオブジェクトの情報を取得
RayCrossInformation StageEditor::GetClickedWorldPosInformation(CollisionMesh& collisionmesh,const glm::mat4& view, const glm::mat4& projection){
    double mx, my;
    Input::GetMousePosition(mx, my);
    glm::vec3 rayOrigin, rayDir;
    //クリック位置のワールド座標取得
    screenPosToWorldRay(mx, my, framebufferWidth,framebufferHeight, view,projection, rayOrigin,rayDir);
    float dist;
    glm::vec3 normal;
    RayCrossInformation result;
    if (collisionmesh.raycast(rayOrigin, rayDir, dist, normal))
    {
        glm::vec3 hitPos = rayOrigin + rayDir * dist;
        std::cout << "hitPos.y=" << hitPos.y << std::endl;
        
        result.ishit = true;
        result.hitPos = hitPos;
        result.normal = normal;
        result.dist = dist;
        return result;
    }
    result.ishit = false;
    result.hitPos = glm::vec3(0.0f);
    result.normal = glm::vec3(0.0f);
    result.dist = 0;
    return result;

}