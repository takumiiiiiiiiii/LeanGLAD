// #pragma once

// #include <glm/glm.hpp>
// #include <glm/gtc/matrix_transform.hpp>
// #include <glm/gtc/type_ptr.hpp>
// #include <glad/glad.h> 
// #include <vector>
// #include "Shader.h"
// #include "Entity/Object.h"
// #include <string>
// #include <iostream>
// //点ライト
// struct PointLightParameter {    
//     glm::vec3 position{0.0f};
//     float constant{1.0f};
//     float linear{0.09f};
//     float quadratic{0.032f};
//     glm::vec3 ambient{0.05f};
//     glm::vec3 diffuse{0.8f};
//     glm::vec3 specular{1.0f};
// };  

// class PointLight: public Object{
//     public:
//         explicit PointLight(PointLightParameter pointLightParameter);
//         ~PointLight();
//         // コピーを禁止して二重解放を防ぐ
//         PointLight(const PointLight&) = delete;
//         PointLight& operator=(const PointLight&) = delete;
//         void Draw(Shader& shader) override;
//     private:
//     //ライトの番号
//     int pointLightNum;

//     PointLightParameter pointLightParameter;
// };
