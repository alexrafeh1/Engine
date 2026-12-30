#version 450 core

//Textures
uniform sampler2D uDiffuseTexture;
uniform sampler2D uNormalTexture;
uniform sampler2D uRoughnessTexture;
uniform sampler2D uMetallicTexture;
uniform sampler2D uAOTexture;
uniform sampler2D gShadow;

uniform int uHasAlbedo;
uniform int uHasNormal;
uniform int uHasRoughness;
uniform int uHasMetallic;
uniform int uHasAO;

//Color
uniform vec4 uColor;
uniform float uRoughness;
uniform float uMetallic;
uniform float uAO;

//lights
uniform int uFirstLight;

uniform int light_type;
uniform vec3 light_dirr;
uniform vec3 light_pos;
uniform vec3 light_color;
uniform float light_intensity;
uniform float light_radius;
uniform float light_innerCutoff;
uniform float light_outerCutoff;

//shadows
uniform mat4 uLightSpaceMatrix;

out vec4 FragColor;

in vec3 Normal;
in vec2 UV;
in vec3 worldPos;

const float PI = 3.14159265359;

//Cam
uniform vec3 uCamPos;

float ShadowCalculation(vec4 fragPosLightSpace, vec3 Normal, vec3 L)
{
    if (fragPosLightSpace.w <= 0.0)
        return 0.0;

    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    if (projCoords.x < 0.0 || projCoords.x > 1.0 ||
        projCoords.y < 0.0 || projCoords.y > 1.0 ||
        projCoords.z < 0.0 || projCoords.z > 1.0)
        return 0.0;

    float closestDepth = texture(gShadow, projCoords.xy).r;
    float currentDepth = projCoords.z;

    float bias = max(
        0.001 * (1.0 - dot(normalize(Normal), normalize(L))),
        0.0001
    );

    return currentDepth - bias > closestDepth ? 1.0 : 0.0;
}


float DistributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness*roughness;
    float a2 = a*a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH*NdotH;

    float nom   = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return nom / denom;
}
// ----------------------------------------------------------------------------
float GeometrySchlickGGX(float NdotV, float roughness)
{
    float r = (roughness + 1.0);
    float k = (r*r) / 8.0;

    float nom   = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return nom / denom;
}
// ----------------------------------------------------------------------------
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}
// ----------------------------------------------------------------------------
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}


void main(){
    
    vec3 V = normalize(uCamPos - worldPos);
    vec3 N = normalize(Normal);

    vec3 L = normalize(-light_dirr);
    vec3 radiance = light_color * light_intensity;
    if(light_type != 0){
        L = normalize(light_pos - worldPos);
        float distance = length(light_pos - worldPos);
        float cutoff = clamp(1.0 - distance / max(light_radius, 0.0001), 0.0, 1.0);
        float attenuation = cutoff * cutoff;

        if(light_type == 1){
            vec3 spotDir = normalize(light_dirr);
            float theta = dot(normalize(-L), spotDir);
            float epsilon = light_innerCutoff - light_outerCutoff;

            float spotIntensity = clamp(
                (theta - light_outerCutoff) / max(epsilon, 0.0001),
                0.0,
                1.0
            );

            attenuation *= spotIntensity;
        }
       
        radiance *= attenuation;
    }
  

    float NdotL = max(dot(N, L), 0.0);
    vec3 H = normalize(V + L);
    float roughness = clamp(uRoughness * (uHasRoughness == 1 ? texture(uRoughnessTexture, UV).g : 1.0), 0.045, 1.0);
    float metallic = uMetallic * (uHasMetallic == 1 ? texture(uMetallicTexture, UV).b : 1.0);
    float ao = uHasAO == 1 ? texture(uAOTexture, UV).r : 1.0;
    vec4 base = uColor;
    if (uHasAlbedo == 1) base *= texture(uDiffuseTexture, UV);
    vec3 albedo = base.rgb;

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    float NDF = DistributionGGX(N, H, roughness);
    float G = GeometrySmith(N, V, L, roughness);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * NdotL + 0.0001;
    vec3 specular = numerator / denominator;

    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    vec3 Lo = (kD * albedo / PI + specular) * radiance * NdotL;

    vec3 color = Lo;
    if(uFirstLight == 1){
        vec3 ambient = vec3(0.03) * albedo * ao;
        color = ambient + Lo;
        color = color / (color + vec3(1.0));
        color = pow(color, vec3(1.0/2.2));
    }

    vec4 fragPosLightSpace = uLightSpaceMatrix * vec4(worldPos, 1.0);
    float shadow = ShadowCalculation(fragPosLightSpace, N, L);

    FragColor = vec4(color, base.a);
}

