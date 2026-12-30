#version 450 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aNormal;
layout(location = 2) in vec2 aUV;
layout(location = 3) in vec4 aTangent;


uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 Normal;
out vec2 UV;
out vec3 FragPos;
out vec3 Tangent;
out vec3 Bitangent;


void main()
{
    vec4 worldPosition = uModel * vec4(aPosition, 1.0);

    mat3 normalMatrix = transpose(inverse(mat3(uModel)));

    vec3 N = normalize(normalMatrix * aNormal);
    vec3 T = normalize(mat3(uModel) * aTangent.xyz);

    T = normalize(T - dot(T, N) * N);

    vec3 B = normalize(cross(N, T)) * aTangent.w;

    Normal = N;
    Tangent = T;
    Bitangent = B;

    UV = aUV;
    FragPos = worldPosition.xyz;

    gl_Position = uProjection * uView * worldPosition;
}