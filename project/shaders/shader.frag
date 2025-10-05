#version 450
#define MAX_LIGHTS 64

const float PI = 3.14159265359;

layout(location = 0) in vec2 fragUV;

layout(location = 0) out vec4 outHdr;

// Light Data Structure
struct Light {
    vec4 position;       // w: type (0=dir, 1=point)
    vec4 colorIntensity; // RGB: color, A: intensity
    vec4 params;         // X: range
};


layout(set = 0, binding = 0) uniform CameraUBO 
{
    mat4 view;
    mat4 proj;
    vec3 cameraPos;
} cam;

layout(std430, set = 0, binding = 1) readonly buffer Lights {
    Light lights[MAX_LIGHTS];
} lightBuffer;


// GBuffer sampler
layout(set = 2, binding = 0) uniform sampler2D gAlbedo;
layout(set = 2, binding = 1) uniform sampler2D gNR;
layout(set = 2, binding = 2) uniform sampler2D gAOME;
layout(set = 2, binding = 3) uniform sampler2D gDepth;

vec3 GetWorldPos(vec2 uv, float depth)
{
    vec4 clip = vec4(uv * 2.0 - 1.0, depth, 1.0);
    // From clip space to view space
    vec4 worldPos = inverse(cam.proj * cam.view) * clip;
    return worldPos.xyz / worldPos.w;
}

// Fresnel-Schlick approximation
vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(1.0 - cosTheta, 5.0);
}

// GGX microfacet distribution function
float D_GGX(float NoH, float alpha)
{
    float a2 = alpha * alpha;
    float denom = (NoH * a2 - NoH) * NoH + 1.0;
    return a2 / (3.14159265 * denom * denom);
}

// Smith's GGX visibility function
float V_SmithGGX(float NoV, float NoL, float alpha)
{
    float k = (alpha + 1.0);
    k = (k * k) / 8.0; 
    float gv = NoV / (NoV * (1.0 - k) + k);
    float gl = NoL / (NoL * (1.0 - k) + k);
    return gv * gl;
}

// Light Calculation
vec3 CalculateLight(Light light, vec3 P, vec3 N, vec3 V, 
                    vec3 albedo, float roughness, float metallic) 
{
    vec3 L;
    vec3 radiance;
    float attenuation = 1.0;
    
    // Directional Light (w=0) -> infinite radiance source
    if (light.position.w == 0.0) 
    {
        L = normalize(-light.position.xyz);  // assuming light.position.xyz is direction *from* light
        radiance = light.colorIntensity.rgb * light.colorIntensity.a;
    }
    // Point Light (w=1) -> inverse-square falloff
    else {
        vec3 Lvec = light.position.xyz - P;
        float distance = length(Lvec);
        L = normalize(Lvec);
        
        attenuation = 1.0 / max(distance * distance, 0.0001);

        // Artistic falloff (optional)
        if (light.params.x > 0.0) {
            float normalizedDistance = clamp(distance / light.params.x, 0.0, 1.0);
            float falloff = 1.0 - pow(normalizedDistance, 4.0);
            attenuation *= falloff;
        }
        
        radiance = light.colorIntensity.rgb * light.colorIntensity.a * attenuation;
    }

    // PBR calculations
    vec3 H = normalize(V + L);
    vec3 F0 = mix(vec3(0.04), albedo, metallic);

    float NoV = max(dot(N, V), 0.0);
    float NoL = max(dot(N, L), 0.0);
    float NoH = max(dot(N, H), 0.0);

    float NDF = D_GGX(NoH, roughness);
    float G   = V_SmithGGX(NoV, NoL, roughness);
    vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);
    
    vec3 kS = F;
    vec3 kD = (vec3(1.0) - kS) * (1.0 - metallic);
    
    vec3 numerator   = NDF * G * F;
    float denominator = 4.0 * NoV * NoL + 0.0001;
    vec3 specular    = numerator / denominator;
    
    return (kD * albedo / PI + specular) * radiance * NoL;
}

void main() 
{
    vec4 albedo = texture(gAlbedo, fragUV);
    vec4 nr = texture(gNR, fragUV);
    vec4 aome = texture(gAOME, fragUV);

    float roughness = clamp(nr.w, 0.04, 1.0);
    float metallic = aome.g;
    //float ao = aome.r;

    float depth = texelFetch(gDepth, ivec2(gl_FragCoord.xy), 0).r;
    vec3 worldPos = GetWorldPos(fragUV, depth);

    vec3 viewDirection = normalize(cam.cameraPos - worldPos);
    vec3 normal = normalize(nr.xyz * 2.0 - 1.0);    

    vec3 Lo = vec3(0.0);       
    int lightCount = min(lightBuffer.lights.length(), MAX_LIGHTS);

    for(int i=0; i<lightBuffer.lights[0].params.y; ++i)
    {
        Lo += CalculateLight(lightBuffer.lights[i], worldPos, normal,  viewDirection, albedo.rgb, roughness, metallic);
    }

    outHdr = vec4(Lo, 1.0);
}