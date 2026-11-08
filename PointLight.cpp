// #include "PointLight.h"

// PointLight::PointLight(PointLightParameter pointLightParameter){

// }

// void PointLight::Draw(Shader& shader){
//     std::string PointLight = "pointLights[" + std::to_string(pointLightNum) + "].";
//     pointLightParameter.position = transform.GetPosition();
//     shader.setVec3(PointLight + "position", pointLightParameter.position);
//     shader.setVec3(PointLight + "ambient", pointLightParameter.ambient);
//     shader.setVec3(PointLight + "diffuse", pointLightParameter.diffuse);
//     shader.setVec3(PointLight + "specular", pointLightParameter.specular);
//     shader.setFloat(PointLight + "constant", pointLightParameter.constant);
//     shader.setFloat(PointLight + "linear", pointLightParameter.linear);
//     shader.setFloat(PointLight + "quadratic", pointLightParameter.quadratic);
// }