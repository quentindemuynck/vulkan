#version 450


layout(location = 0) in vec2 v_TexCoord;


layout(location = 0) out vec4 outGBuffer;


layout(set = 0, binding = 0) uniform CameraUBO {
    vec3 lightDir; 
    float pad0;
    vec3 lightColor;
    float pad1;
} cameraUBO;

layout(set = 1, binding = 0) uniform sampler2D diffuseSampler;

void main()
{

    vec3 albedo = texture(diffuseSampler, v_TexCoord).rgb;

    outGBuffer = vec4(albedo, 1.0);
}
