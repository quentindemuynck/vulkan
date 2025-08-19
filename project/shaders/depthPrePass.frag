#version 450
#extension GL_KHR_vulkan_glsl : enable

layout(set =1, binding = 0)  uniform sampler2D albedo;
layout(location = 0) in vec2 fragTexCoord;

void main() 
{
	vec4  baseColor = texture(albedo,   fragTexCoord).rgba;
	
	if(baseColor.a < 0.95)
	{
		discard;
	}
}