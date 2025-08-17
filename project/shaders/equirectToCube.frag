#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) out vec4 fragColor;

layout(set=0, binding=0) uniform sampler2D uEquirect;

layout(push_constant) uniform Push {
    int  face;        // 0..5 in Vulkan order: +X,-X,+Y,-Y,+Z,-Z
    int  faceSize;    // resolution of the cubemap face (e.g., 512)
} pc;

const float PI = 3.14159265359;

vec3 faceUVToDir(int face, vec2 uv) {
    // uv in [-1,1], +u = right, +v = up
    float u = uv.x;
    float v = uv.y;

    if (face == 0) return normalize(vec3( 1.0,  v, -u)); // +X
    if (face == 1) return normalize(vec3(-1.0,  v,  u)); // -X
    if (face == 2) return normalize(vec3( u,  1.0, -v)); // +Y
    if (face == 3) return normalize(vec3( u, -1.0,  v)); // -Y
    if (face == 4) return normalize(vec3( u,  v,  1.0)); // +Z
    return           normalize(vec3(-u,  v, -1.0));      // -Z
}

// rotate so a Y-up HDR becomes Z-up in your world
vec3 yUp_to_zUp(vec3 d) {
    return vec3(d.x, -d.z, d.y); // +90° about +X
}

vec3 sampleEquirect(vec3 dir) {
    dir = normalize(dir);
    float phi   = atan(dir.z, dir.x);                 // [-pi, pi]
    float theta = acos(clamp(dir.y, -1.0, 1.0));      // [0, pi]
    vec2 uv = vec2((phi + PI) / (2.0*PI), theta / PI);
    return texture(uEquirect, uv).rgb;
}

void main() {
    // pixel coords
    vec2 pix = gl_FragCoord.xy;

    // to NDC [-1,1]. use faceSize from push constants
    float s = float(pc.faceSize);
    vec2 ndc = 2.0 * ((pix + 0.5) / vec2(s)) - 1.0;

    // image V grows down; flip so +v is up
    ndc.y = -ndc.y;

    vec3 dir = faceUVToDir(pc.face, ndc);
    dir = yUp_to_zUp(dir); // remove this if you prefer to rotate at sample time

    vec3 col = sampleEquirect(dir);
    fragColor = vec4(col, 1.0);
}
