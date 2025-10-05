#version 450
layout(location = 0) in vec2 fragUV;
layout(set = 3, binding = 0)  uniform sampler2D hdrTexture;

layout(location = 0) out vec4 outColor;

layout(push_constant) uniform CameraPhysics 
{
    float aperture;       // f-stop
    float shutterSpeed;   // seconds
    float ISO;            // ISO value
} cam;

// ACES Filmic
vec3 aces(vec3 color) {
    const float a = 2.51;
    const float b = 0.03;
    const float c = 2.43;
    const float d = 0.59;
    const float e = 0.14;
    return clamp((color*(a*color+b))/(color*(c*color+d)+e), 0.0, 1.0);
}

float calculateEV100(float aperture, float shutterSpeed, float ISO) 
{
    return log2((aperture * aperture) / shutterSpeed * 100.0 / ISO);
}

void main()
{

    vec3 color = texture(hdrTexture, fragUV).rgb;

    // Calculate EV100
    float ev100 = calculateEV100(cam.aperture, cam.shutterSpeed, cam.ISO);

    float exposure = 1.0 / (1.2 * exp2(ev100));
    vec3 exposedColor = color * exposure;
    vec3 finalColor = aces(exposedColor);

	outColor = vec4(finalColor,1.0);
}