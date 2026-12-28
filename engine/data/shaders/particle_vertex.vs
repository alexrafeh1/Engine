#version 450 core

layout(location = 0) in vec2 aPosition;
layout(location = 1) in vec2 aUV;
layout(location = 2) in vec3 aOffsetPosition;
layout(location = 3) in vec3 aColor;
layout(location = 4) in float aSize;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;
uniform vec3 uCameraRight;
uniform vec3 uCameraUp;

out vec2 UV;
out vec3 Color;

void main()
{
    vec3 particleWorldPosition = vec3(uModel * vec4(aOffsetPosition, 1.0));
    vec3 billboardOffset = uCameraRight * aPosition.x * aSize + uCameraUp * aPosition.y * aSize;
    vec3 worldPosition = particleWorldPosition + billboardOffset;
    gl_Position = uProjection * uView * vec4(worldPosition, 1.0);
    Color = aColor;
    UV = aUV;
}