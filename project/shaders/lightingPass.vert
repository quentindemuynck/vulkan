#version 450
#extension GL_KHR_vulkan_glsl : enable


layout(location = 0) out vec2 vUV;

void main() 
{
    // full-screen triangle
    vec2 p = (gl_VertexIndex == 0) ? vec2(-1.0,-1.0)
           : (gl_VertexIndex == 1) ? vec2( 3.0,-1.0)
                                   : vec2(-1.0, 3.0);
    gl_Position = vec4(p, 0.0, 1.0);
    vUV = 0.5 * (p + 1.0);

}