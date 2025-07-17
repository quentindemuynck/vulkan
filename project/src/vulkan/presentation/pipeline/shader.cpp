#include "shader.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace fs = std::filesystem;

namespace QVR
{
	Shader::Shader(VkDevice device, const std::string& filename)
		:m_device(device), m_filename(filename)
	{
		createShaderModule(device, readFile(filename));
	}

	Shader::~Shader()
	{
		DestroyShader();
	}

	std::vector<char> Shader::readFile(const std::string& filename) // returns byte array from the shader
	{

		std::ifstream file(filename, std::ios::ate | std::ios::binary);

		if (!file.is_open()) 
		{
			throw std::runtime_error("failed to open shader file!");
		}

		size_t fileSize = (size_t)file.tellg(); // get the size of the file (ate starts at the end)
		std::vector<char> buffer(fileSize);

		file.seekg(0);
		file.read(buffer.data(), fileSize);
		file.close();
		return buffer; // return the byte array
	}

	void Shader::DestroyShader()
	{
		if (m_shaderModule != VK_NULL_HANDLE)
		{
			vkDestroyShaderModule(m_device, m_shaderModule, nullptr);
			m_shaderModule = VK_NULL_HANDLE;
			std::cout << "Shader module destroyed: " << m_filename << "!" << std::endl;
		}
	}

	void Shader::createShaderModule(VkDevice device, const std::vector<char>& code)
	{
		VkShaderModuleCreateInfo createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
		createInfo.codeSize = code.size();
		createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());
		if (vkCreateShaderModule(device, &createInfo, nullptr, &m_shaderModule) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create shader module!");
		}
	}
}
