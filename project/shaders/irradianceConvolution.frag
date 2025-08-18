#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(location = 0) out vec4 fragColor;

layout(set=0, binding=0) uniform samplerCube uEnvironmentMap;

layout(push_constant) uniform Push {
    int face;      
    int faceSize;  
} pc;

layout(location = 0) in vec2 vUV;

const float PI = 3.14159265359;


vec3 faceUVToDir(int face, vec2 uv) 
{
    float u = uv.x;
    float v = uv.y;

    if (face == 0) return normalize(vec3( 1.0,  v, -u)); // +X
    if (face == 1) return normalize(vec3(-1.0,  v,  u)); // -X
    if (face == 2) return normalize(vec3( u,  1.0, -v)); // +Y
    if (face == 3) return normalize(vec3( u, -1.0,  v)); // -Y
    if (face == 4) return normalize(vec3( u,  v,  1.0)); // +Z
    return           normalize(vec3(-u,  v, -1.0));      // -Z
}

// rotate
vec3 yUp_to_zUp(vec3 d) 
{
    return vec3(d.x, -d.z, d.y);
}

// Simple tangent basis from normal
void tangentBasis(in vec3 n, out vec3 t, out vec3 b)
{
    vec3 up = abs(n.y) < 0.999 ? vec3(0.0,1.0,0.0) : vec3(1.0,0.0,0.0);
    t = normalize(cross(up, n));
    b = cross(n, t);
}

void main()
{
    vec2 pix = gl_FragCoord.xy;
    float s  = float(pc.faceSize);
    vec2 ndc = 2.0 * ((pix + 0.5) / vec2(s)) - 1.0;
    ndc = vec2(ndc.y, ndc.x);

    vec3 N = yUp_to_zUp(faceUVToDir(pc.face, ndc));
    N = normalize(N);

    vec3 up = (abs(N.y) < 0.999) ? vec3(0.0, 1.0, 0.0) : vec3(1.0, 0.0, 0.0);
    vec3 T  = normalize(cross(up, N));
    vec3 B  = cross(N, T);

    vec3 irradiance = vec3(0.0);
    const float sampleDelta = 0.025; 
    float nrSamples = 0.0;

    // hemisphere integration
    for (float phi = 0.0; phi < 2.0 * PI; phi += sampleDelta) {
        for (float theta = 0.0; theta < 0.5 * PI; theta += sampleDelta) {
            // spherical to cartesian (in tangent space)
            vec3 tangentSample = vec3(
                sin(theta) * cos(phi),
                sin(theta) * sin(phi),
                cos(theta)
            );

            // tangent space to world
            vec3 sampleVec = tangentSample.x * T +
                             tangentSample.y * B +
                             tangentSample.z * N;

            irradiance += texture(uEnvironmentMap, sampleVec).rgb
                        * cos(theta) * sin(theta);

            nrSamples++;
        }
    }

    irradiance = PI * irradiance * (1.0 / nrSamples);
    fragColor = vec4(irradiance, 1.0);
}
