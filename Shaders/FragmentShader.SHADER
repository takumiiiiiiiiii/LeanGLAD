#version 330 core
out vec4 FragColor;
// in vec3 ourColor;
in vec2 TexCoord;
in vec3 Normal;
in vec3 FragPos;
struct Material
{
    sampler2D texture_diffuse1;
    sampler2D texture_diffuse2;
    sampler2D texture_specular1;
};

struct Light {
    vec3 position;
  
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

uniform Material material;
uniform vec3 lightColor;
uniform vec3 lightMarkerColor;
uniform vec3 lightPos;
uniform bool isLightSource;
uniform vec3 viewPos;//カメラ位置
void main()
{
    if (isLightSource)
    {
        FragColor = vec4(lightMarkerColor, 1.0);
        return;
    }

    //環境光
    float ambientStrength = 0.2;
    vec3 ambient = ambientStrength * lightColor;
    //拡散光
    vec3 norm = normalize(Normal);//法線ベクトルの正規化
    vec3 lightDir = normalize(lightPos - FragPos);//照らされるピクセルからライトへのベクトル
    float diff = max(dot(norm, lightDir), 0.0);//二つのベクトルの内積により角度を求める(長さ1のベクトルの内積は間の角度になる)
    vec3 diffuse = diff * lightColor;

    //鏡面反射
    float specularStrength = 0.5;//ハイライトの強さ
    vec3 viewDir = normalize(viewPos - FragPos);///照らされるピクセルからカメラへのベクトル
    vec3 reflectDir = reflect(-lightDir, norm);//カメラからピクセルの向きの光がnormに反射した時のベクトル
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), 128);//反射光がカメラに届くか計算し、powにより反射方向とカメラ方向が一致した時は光るようになる
    vec3 specular = specularStrength * spec * lightColor;

    vec3 result = (ambient + diffuse + specular) * vec3(texture(material.texture_diffuse1, TexCoord));

    FragColor = vec4(result, 1.0);

    
}