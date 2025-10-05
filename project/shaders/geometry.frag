#version 450
layout(early_fragment_tests) in;

layout(location = 0) in vec3 fragColor;
layout(location = 1) in vec2 fragUV;
layout(location = 2) in vec3 fragNormal;
layout(location = 3) in vec4 fragTangent;
layout(location = 4) in vec3 fragBitangent;

//Material set
layout(set = 1, binding = 0) uniform sampler2D uBaseColor;
layout(set = 1, binding = 1) uniform sampler2D uNormal;
layout(set = 1, binding = 2) uniform sampler2D uMetallicRoughness;

// Factors
layout(push_constant) uniform MatFactors {
    layout(offset = 64) vec4 baseColorFactor; // rgba
    float metallicFactor;
    float roughnessFactor;
} mat;

layout(location = 0) out vec4 outAlbedo;   // RT0
layout(location = 1) out vec4 outNR;       // RT1: normal.xyz (0..1), roughness
layout(location = 2) out vec4 outAOME;     // RT2: ao, metallic, emissive, unused


vec3 decodeNormalMap(vec3 encoded) 
{
    return normalize(encoded * 2.0 - 1.0);
}

void main() 
{
    vec4  baseColor = texture(uBaseColor, fragUV) * mat.baseColorFactor;

    vec4 mr = texture(uMetallicRoughness, fragUV);
    float roughness = clamp(mr.g * mat.roughnessFactor, 0.04, 1.0);
    float metallic = clamp(mr.b * mat.metallicFactor, 0.0, 1.0);
    //float ao = texture(uOcclusion, fragUV).r;
    vec3  Nmap = decodeNormalMap(texture(uNormal,  fragUV).rgb);

    // Alpha test
    if(baseColor.a < 0.95) discard;


    mat3 TBN = mat3(normalize(fragTangent.xyz), normalize(fragBitangent), normalize(fragNormal));
    vec3 nWorld = normalize(TBN * Nmap);

    vec3 nEnc = nWorld * 0.5 + 0.5;

    outAlbedo = baseColor;
    outNR = vec4(nEnc, roughness);
    outAOME = vec4(1.0, metallic, 0.0, 0.0);

    //outAlbedo = vec4(T * 0.5 + 0.5, 1.0); // Visualize tangent
    //outAlbedo = vec4(B * 0.5 + 0.5, 1.0); // Visualize bitangent
    //outAlbedo = vec4(N * 0.5 + 0.5, 1.0); // Visualize normal

}