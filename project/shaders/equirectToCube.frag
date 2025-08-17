#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(set = 0, binding = 0) uniform sampler2D uEquirect;
layout(location = 0) in  vec2 vUV;
layout(location = 0) out vec4 outColor;

layout(push_constant) uniform PC { int face; } pc;

// Face order is 0:+X, 1:-X, 2:+Y, 3:-Y, 4:+Z, 5:-Z.
vec3 faceDir(int f, vec2 uv01)
{
    float u = 2.0 * uv01.x - 1.0;
    float v = 2.0 * uv01.y - 1.0;

    
    if (f == 0) return normalize(vec3( 1.0,  v, -u)); // +X
    if (f == 1) return normalize(vec3(-1.0,  v,  u)); // -X
    if (f == 2) return normalize(vec3(  u,  1.0, -v)); // +Y
    if (f == 3) return normalize(vec3(  u, -1.0,  v)); // -Y
    if (f == 4) return normalize(vec3(  u,  v,  1.0)); // +Z
                return normalize(vec3(-u,  v, -1.0)); // -Z
}

vec2 dirToEquirect(vec3 d)
{
    float phi   = atan(d.z, d.x);                       
    float theta = asin(clamp(d.y, -1.0, 1.0));         
    float u = 0.5 + phi / (2.0 * 3.141592653589793);
    float v = 0.5 - theta / 3.141592653589793;
    return vec2(u, v);
}

void main()
{
    vec3 dir = faceDir(pc.face, vUV);
    vec2 uv  = dirToEquirect(dir);

    vec3 hdr = texture(uEquirect, uv).rgb;

    outColor = vec4(hdr, 1.0);
}
