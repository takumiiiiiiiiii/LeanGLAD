#include "ModelObject.h"

ModelObject::ModelObject(std::string const &modelPath)
: model(modelPath){

}

void ModelObject::Draw(Shader& shader){
    shader.setMat4("model", transform.GetModelMatrix());
    model.Draw(shader);
}

glm::vec3 ModelObject::GetPosition() const
{
    return transform.GetPosition();
}

void ModelObject::SetPosition(const glm::vec3& pos)
{
    transform.SetPosition(pos);
}

void ModelObject::SetScale(glm::vec3 scale)
{
    transform.SetScale(scale);
}
