#pragma once
#include <string>
#include <vector>
#include "vulkan/vulkan.h"

namespace QVR
{
	class Shader final
	{
	public:
		Shader(VkDevice device, const std::string& filename);
		Shader(const Shader&) = delete;
		Shader(Shader&&) = delete;
		Shader& operator=(const Shader&) = delete;
		Shader& operator=(Shader&&) = delete;
		~Shader();

		static std::vector<char> readFile(const std::string& filename);

		VkShaderModule getShaderModule() const { return m_shaderModule; }
	private:
		void DestroyShader();
		void createShaderModule(VkDevice device, const std::vector<char>& code);
		VkShaderModule m_shaderModule { VK_NULL_HANDLE };
		std::string m_filename; // Store the filename for debugging purposes
		VkDevice m_device{ VK_NULL_HANDLE };
	};
}
