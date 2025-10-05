#version 450


layout(push_constant) uniform PushConstants {
    mat4 model;
} pushConstants;

layout(set = 0, binding = 0) uniform UniformBufferObject {
    mat4 view;
    mat4 proj;
    vec3 cameraPos;
} ubo;

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inColor;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec3 inNormal;
layout(location = 4) in vec4 inTangent;

layout(location = 0) out vec3 fragColor;
layout(location = 1) out vec2 fragUV;
layout(location = 2) out vec3 fragNormal;
layout(location = 3) out vec4 fragTangent;
layout(location = 4) out vec3 fragBitangent;

void main() 
{
    mat4 modelView = ubo.view * pushConstants.model;

    gl_Position = ubo.proj * modelView * vec4(inPosition, 1.0);
    fragColor = inColor;
    fragUV = inUV;

     // Build TBN in WORLD space
    mat3 M = inverse(transpose(mat3(pushConstants.model)));

    vec3 T = M * inTangent.xyz;
    vec3 N = M * inNormal;

    // RIGHT HANDED
    vec3 B = normalize(cross(N, T.xyz)) * inTangent.w;
    B  = M * B;

    fragNormal = N;
    fragTangent = vec4(M * inTangent.xyz, inTangent.w);
    fragBitangent = B;
}