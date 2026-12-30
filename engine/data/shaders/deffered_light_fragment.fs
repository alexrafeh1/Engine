#version 450 core

//textures
uniform sampler2D gDiffuse;
uniform sampler2D gNormal;
uniform sampler2D gMaterial;
uniform sampler2D gDepth;
uniform sampler2D gShadow;


uniform int uFirstPass;
uniform bool uShadows;
uniform bool uResolve;
uniform sampler2D uLighting;

in vec2 UV;

//Shadow
uniform mat4 uLightSpaceMatrix;

//lights
uniform int light_type;
uniform vec3 light_dirr;
uniform vec3 light_pos;
uniform vec3 light_color;
uniform float light_intensity;
uniform float light_radius;
uniform float light_innerCutoff;
uniform float light_outerCutoff;

//Cam
uniform vec3 uCamPos;
uniform mat4 UInverseProjection;
uniform mat4 uInverseView;

out vec4 FragColor;

const float PI = 3.14159265359;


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


vec3 GetWorldPosition(vec2 uv, float depth, mat4 invProjection, mat4 invView) {
    vec2 ndc = uv * 2.0 - 1.0;
    vec4 clip = vec4(ndc, depth * 2.0 - 1.0, 1.0);
    vec4 viewPos = invProjection * clip;
    viewPos /= viewPos.w;
    vec3 worldPos = (invView * viewPos).xyz;
    return worldPos;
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

    if (uResolve) {
        vec3 color = texture(uLighting, UV).rgb;
        color = color / (color + vec3(1.0));
        FragColor = vec4(pow(max(color, vec3(0)), vec3(1.0/2.2)), 1.0);
        return;
    }
    vec4 normalRoughness = texture(gNormal, UV);
    vec3 albedo = texture(gDiffuse, UV).rgb;

    float depth = texture(gDepth, UV).r;
    if (depth >= 1.0)
    {
        discard;
    }

    vec3 worldPos = GetWorldPosition(UV, texture(gDepth, UV).r, UInverseProjection, uInverseView);
    vec3 V = normalize(uCamPos - worldPos);
    vec3 N = normalize(normalRoughness.rgb);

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
    float roughness = clamp(normalRoughness.a, 0.045, 1.0);
    float metallic = texture(gMaterial, UV).r;
    float ao = texture(gMaterial, UV).g;

    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    float NDF = DistributionGGX(N, H, roughness);
    float G = GeometrySmith(N, V, L, roughness);
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * NdotL + 0.0001;
    vec3 specular = numerator / denominator;

    vec3 kD = (vec3(1.0) - F) * (1.0 - metallic);
    vec3 Lo = (kD * albedo / PI + specular) * radiance * NdotL;

    vec4 fragPosLightSpace = uLightSpaceMatrix * vec4(worldPos, 1.0);
    float shadow = uShadows ? ShadowCalculation(fragPosLightSpace, N, L) : 0.0;
    vec3 ambient = uFirstPass == 1 ? vec3(0.03) * albedo * ao : vec3(0);
    FragColor = vec4(ambient + (1.0 - shadow) * Lo, 1.0);
}
