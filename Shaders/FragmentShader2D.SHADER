#version 330 core
in vec2 TexCoord;
out vec4 FragColor;

uniform sampler2D texture1;

void main()
{
    vec4 color = texture(texture1, TexCoord);
    if (color.a < 0.01) discard;   // 透明部分は描かない
    FragColor = color;
}