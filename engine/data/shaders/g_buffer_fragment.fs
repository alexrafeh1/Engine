#version 450 core

layout(location=0) out vec4 gAlbedo;
layout(location=1) out vec4 gNormalRoughness;
layout(location=2) out vec2 gMaterial;

//Textures
uniform sampler2D uDiffuseTexture;
uniform sampler2D uNormalTexture;
uniform sampler2D uRoughnessTexture;
uniform sampler2D uMetallicTexture;
uniform sampler2D uEmissiveTexture;
uniform sampler2D uAOTexture;


uniform int uHasAlbedo;
uniform int uHasNormal;
uniform int uHasRoughness;
uniform int uHasMetallic;
uniform int uHasAO;
uniform int uHasEmissive;


//Color
uniform vec4 uColor;
uniform bool uAlphaMasked;
uniform float uAlphaCutoff;
uniform float uRoughness;
uniform float uMetallic;
uniform float uAO;

in vec3 Normal;
in vec2 UV;
in vec3 Tangent;
in vec3 Bitangent;

void main()
{
    vec4 albedo = uColor;

    if (uHasAlbedo == 1)
        albedo *= texture(uDiffuseTexture, UV);

    if (uAlphaMasked && albedo.a < uAlphaCutoff)
        discard;

    vec3 normal = normalize(Normal);


    if (uHasNormal == 1)
    {
        vec3 normalMap = texture(uNormalTexture, UV).rgb;
        normalMap = normalize(normalMap * 2.0 - 1.0);

        mat3 TBN = mat3(
            normalize(Tangent),
            normalize(Bitangent),
            normalize(Normal)
        );

        normal = normalize(TBN * normalMap);
    }

    float roughness = uRoughness;
    float metallic = uMetallic;
    float ao = 1.0;

     if (uHasRoughness == 1)
         roughness *= texture(uRoughnessTexture, UV).g;

     if (uHasMetallic == 1)
         metallic *= texture(uMetallicTexture, UV).b;

     if (uHasAO == 1)
        ao = texture(uAOTexture, UV).r;

    gAlbedo = albedo;
    gNormalRoughness = vec4(normal, roughness);
    gMaterial = vec2(metallic, ao);

    
}

