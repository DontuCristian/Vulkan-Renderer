#version 450
layout(location = 1) in vec2 fragUV; // Must match vertex shader
layout(set = 1, binding = 0) uniform sampler2D textureSampler;

void main() 
{
    vec4 color = texture(textureSampler,fragUV);

    const float alphaThreshold = 0.95;

    if(color.a < alphaThreshold)
    {
        discard;
    }

}