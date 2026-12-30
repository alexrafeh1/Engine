#version 450 core

layout(location = 0) in vec3 aPosition;
layout(location = 2) in vec2 aUV;

uniform mat4 uModel;
uniform mat4 uLightSpaceMatrix;

out vec2 UV;

void main()
{
    UV = aUV;
    gl_Position = uLightSpaceMatrix * uModel * vec4(aPosition, 1.0);
}
