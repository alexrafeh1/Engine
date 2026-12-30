#version 450 core

//textures
uniform sampler2D gDiffuse;
uniform sampler2D gNormal;
uniform sampler2D gMaterial;
uniform sampler2D gDepth;
uniform sampler2DShadow gShadow;


uniform int uFirstPass;
uniform bool uShadows;
uniform bool uResolve;
uniform sampler2D uLighting;

in vec2 UV;

//Shadow
uniform mat4 uLightSpaceMatrix;
uniform mat4 uView;
uniform float uShadowTexelWorldSize;
uniform float uShadowDistance;
uniform float uShadowSoftness;
uniform float uShadowBias;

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

    float shadow = uShadows && NdotL > 0.0 && any(greaterThan(radiance, vec3(0.0)))
        ? ShadowCalculation(worldPos, N, L) : 0.0;
    vec3 ambient = uFirstPass == 1 ? vec3(0.03) * albedo * ao : vec3(0);
    FragColor = vec4(ambient + (1.0 - shadow) * Lo, 1.0);
}
