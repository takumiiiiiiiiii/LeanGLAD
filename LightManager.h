// #pragma once

// #include <glm/glm.hpp>
// #include <glm/gtc/matrix_transform.hpp>
// #include <glm/gtc/type_ptr.hpp>
// #include <glad/glad.h> 
// #include <vector>
// #include <string>
// #include "Shader.h"
// //方向ライト
// struct DirLight {
//     glm::vec3 direction;
  
//     glm::vec3 ambient;
//     glm::vec3 diffuse;
//     glm::vec3 specular;
// };  


// class LightManager{
//     public:
//         LightManager();
//         void SetMaterial();
//         void SetDirLight();
//         void SetPointLight();
//         void Draw(Shader &shader);
//     private:
//         //レンダリングデータ
//         std::vector<PointLight> pointLights;
//         void setupMesh();
// };
