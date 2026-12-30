#version 450 core

//Textures
uniform sampler2D uDiffuseTexture;
uniform sampler2D uNormalTexture;
uniform sampler2D uRoughnessTexture;
uniform sampler2D uMetallicTexture;
uniform sampler2D uAOTexture;
uniform sampler2DShadow gShadow;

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
uniform bool uShadows;
uniform mat4 uLightSpaceMatrix;
uniform mat4 uView;
uniform float uShadowTexelWorldSize;
uniform float uShadowDistance;
uniform float uShadowSoftness;
uniform float uShadowBias;

out vec4 FragColor;

in vec3 Normal;
in vec2 UV;
in vec3 worldPos;

const float PI = 3.14159265359;

//Cam
uniform vec3 uCamPos;

// Percentage-closer filtering: average depth comparisons, not depth values.
// The comparison sampler also bilinearly filters each 2x2 footprint.
float ShadowCalculation(vec3 worldPosition, vec3 N, vec3 L)
{
    vec4 clip = uLightSpaceMatrix * vec4(worldPosition, 1.0);
    if (clip.w <= 0.0)
        return 0.0;

    vec3 proj = clip.xyz / clip.w * 0.5 + 0.5;
    if (any(lessThan(proj, vec3(0.0))) || any(greaterThan(proj, vec3(1.0))))
        return 0.0;

    // Express the receiver bias in world texels; scale it with perspective
    // distance for spot lights instead of using a fixed normalized-depth bias.
    float texelWorld = uShadowTexelWorldSize * (light_type == 1 ? clip.w : 1.0);
    float slope = 1.0 - clamp(dot(N, L), 0.0, 1.0);
    float bias = texelWorld * uShadowBias * (0.25 + 1.25 * slope);
    vec4 biasedClip = clip + uLightSpaceMatrix * vec4(L * bias, 0.0);
    float referenceDepth = biasedClip.z / max(biasedClip.w, 0.00001) * 0.5 + 0.5;

    vec2 texel = 1.0 / vec2(textureSize(gShadow, 0));
    float visibility = 0.0;
    if (uShadowSoftness <= 0.0) {
        visibility = texture(gShadow, vec3(proj.xy, referenceDepth));
    } else {
        for (int y = -1; y <= 1; ++y)
            for (int x = -1; x <= 1; ++x)
                visibility += texture(gShadow, vec3(
                    proj.xy + vec2(x, y) * texel * uShadowSoftness, referenceDepth));
        visibility /= 9.0;
    }

    float shadow = 1.0 - visibility;
    // Fade distant directional shadows instead of exposing a hard map boundary.
    if (light_type == 0) {
        float viewDepth = -(uView * vec4(worldPosition, 1.0)).z;
        shadow *= 1.0 - smoothstep(uShadowDistance * 0.85, uShadowDistance, viewDepth);
    }
    return shadow;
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

    float shadow = uShadows && NdotL > 0.0 && any(greaterThan(radiance, vec3(0.0)))
        ? ShadowCalculation(worldPos, N, L) : 0.0;
    Lo *= 1.0 - shadow;
    vec3 color = Lo;
    if(uFirstLight == 1){
        vec3 ambient = vec3(0.03) * albedo * ao;
        color = ambient + Lo;
        color = color / (color + vec3(1.0));
        color = pow(color, vec3(1.0/2.2));
    }

    FragColor = vec4(color, base.a);
}

