#include "Renderer.h"

namespace QVR {

    Renderer::Renderer(Device& device, SwapChain& swapChain, bool& m_FrameBufferResized)
		: m_Device(device), m_SwapChain(swapChain), m_FramebufferResized(m_FrameBufferResized)
    {
        createRenderPass();
        createDescriptorSetLayout();
        createGraphicsPipeline();
        createLightningPassPipeline();
        createDepthResources();

        m_SwapChain.setDepthResources(&m_DepthImage, &m_DepthImageMemory, &m_DepthImageView);
        m_SwapChain.createFramebuffers(m_RenderPass);
        m_SwapChain.setDepthRecreateCallback([this]() {
            createDepthResources();
            });

        createUniformBuffers();
        createDescriptorPool();
        createDescriptorSets();
        createLightingDescriptors();
        createCommandBuffers();
        createSyncObjects();
    }

    Renderer::~Renderer()
    {
        vkDeviceWaitIdle(m_Device.logical());

        vkDestroyDescriptorPool(m_Device.logical(), m_DescriptorPool, nullptr);

        if (m_DescriptorSetLayout_UBO != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(
                m_Device.logical(),
                m_DescriptorSetLayout_UBO,
                nullptr
            );
            m_DescriptorSetLayout_UBO = VK_NULL_HANDLE;
        }


        if (m_DescriptorSetLayout_Textures != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(
                m_Device.logical(),
                m_DescriptorSetLayout_Textures,
                nullptr
                 );
            m_DescriptorSetLayout_Textures = VK_NULL_HANDLE;
            
        }

        if (m_LightingSetLayout != VK_NULL_HANDLE) {
            vkDestroyDescriptorSetLayout(m_Device.logical(), m_LightingSetLayout, nullptr);
            m_LightingSetLayout = VK_NULL_HANDLE;
        }



        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            vkDestroyBuffer(m_Device.logical(), m_UniformBuffers[i], nullptr);
            vkFreeMemory(m_Device.logical(), m_UniformBuffersMemory[i], nullptr);
            vkDestroySemaphore(m_Device.logical(), m_ImageAvailableSemaphores[i], nullptr);
            vkDestroySemaphore(m_Device.logical(), m_RenderFinishedSemaphores[i], nullptr);
            vkDestroyFence(m_Device.logical(), m_InFlightFences[i], nullptr);
        }

        if (m_LightingPipeline)
        {
            vkDestroyPipeline(m_Device.logical(), m_LightingPipeline, nullptr);
            m_LightingPipeline = VK_NULL_HANDLE;
        }

        if (m_GraphicsPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(m_Device.logical(), m_GraphicsPipeline, nullptr);
            m_GraphicsPipeline = VK_NULL_HANDLE;
        }
        if (m_PipelineLayout != VK_NULL_HANDLE) {
            vkDestroyPipelineLayout(m_Device.logical(), m_PipelineLayout, nullptr);
            m_PipelineLayout = VK_NULL_HANDLE;
        }

        // 3) Render pass
        if (m_RenderPass != VK_NULL_HANDLE) {
            vkDestroyRenderPass(m_Device.logical(), m_RenderPass, nullptr);
            m_RenderPass = VK_NULL_HANDLE;
        }

        vkDestroyImageView(m_Device.logical(), m_DepthImageView, nullptr);
        vkDestroyImage(m_Device.logical(), m_DepthImage, nullptr);
        vkFreeMemory(m_Device.logical(), m_DepthImageMemory, nullptr);
    }

    void Renderer::drawFrame(const std::vector<Model*>& models, uint32_t currentFrame, Camera& camera)
    {
        // Wait for previous frame
        vkWaitForFences(m_Device.logical(), 1, &m_InFlightFences[m_CurrentFrame], VK_TRUE, UINT64_MAX);

        // Acquire next image
        uint32_t imageIndex;
        VkResult result = vkAcquireNextImageKHR(m_Device.logical(), m_SwapChain.getSwapChain(), UINT64_MAX, m_ImageAvailableSemaphores[m_CurrentFrame], VK_NULL_HANDLE, &imageIndex);

        if (result == VK_ERROR_OUT_OF_DATE_KHR) {
            m_SwapChain.recreate(m_RenderPass);
            return;
        }
        else if (result != VK_SUCCESS) {
            throw std::runtime_error("failed to acquire swap chain image!");
        }

        vkResetFences(m_Device.logical(), 1, &m_InFlightFences[m_CurrentFrame]);

        vkResetCommandBuffer(m_CommandBuffers[m_CurrentFrame], 0);

        recordCommandBuffer(m_CommandBuffers[m_CurrentFrame], imageIndex, models);

        updateUniformBuffer(m_CurrentFrame, camera);

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

        VkSemaphore waitSemaphores[] = { m_ImageAvailableSemaphores[m_CurrentFrame] };
        VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT };
        submitInfo.waitSemaphoreCount = 1;
        submitInfo.pWaitSemaphores = waitSemaphores;
        submitInfo.pWaitDstStageMask = waitStages;

        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &m_CommandBuffers[m_CurrentFrame];

        VkSemaphore signalSemaphores[] = { m_RenderFinishedSemaphores[m_CurrentFrame] };
        submitInfo.signalSemaphoreCount = 1;
        submitInfo.pSignalSemaphores = signalSemaphores;

        if (vkQueueSubmit(m_Device.graphicsQueue(), 1, &submitInfo, m_InFlightFences[m_CurrentFrame]) != VK_SUCCESS) {
            throw std::runtime_error("failed to submit draw command buffer!");
        }

        // Present the image
        VkPresentInfoKHR presentInfo{};
        presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;

        presentInfo.waitSemaphoreCount = 1;
        presentInfo.pWaitSemaphores = signalSemaphores;

        VkSwapchainKHR swapChains[] = { m_SwapChain.getSwapChain() };
        presentInfo.swapchainCount = 1;
        presentInfo.pSwapchains = swapChains;
        presentInfo.pImageIndices = &imageIndex;
        presentInfo.pResults = nullptr; // Optional

        result = vkQueuePresentKHR(m_Device.graphicsQueue(), &presentInfo);

        if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || m_FramebufferResized)
        {
            m_FramebufferResized = false;
            m_SwapChain.recreate(m_RenderPass);

        }
        else if (result != VK_SUCCESS) {
            throw std::runtime_error("failed to present swap chain image!");
        }

        m_CurrentFrame = (m_CurrentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
    }

    VkShaderModule Renderer::createShaderModule(const std::vector<char>& code)
    {
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = code.size();
        createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());
        VkShaderModule shaderModule;
        if (vkCreateShaderModule(m_Device.logical(), &createInfo, nullptr, &shaderModule) != VK_SUCCESS) {
            throw std::runtime_error("failed to create shader module!");
        }
        return shaderModule;
    }

    void Renderer::createBuffer(VkDeviceSize size, VkBufferUsageFlags usage, VkMemoryPropertyFlags properties, VkBuffer& buffer, VkDeviceMemory& bufferMemory)
    {
        VkBufferCreateInfo bufferInfo{};
        bufferInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufferInfo.size = size;
        bufferInfo.usage = usage;
        bufferInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateBuffer(m_Device.logical(), &bufferInfo, nullptr, &buffer) != VK_SUCCESS) {
            throw std::runtime_error("failed to create buffer!");
        }

        VkMemoryRequirements memRequirements;
        vkGetBufferMemoryRequirements(m_Device.logical(), buffer, &memRequirements);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memRequirements.size;
        allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);

        if (vkAllocateMemory(m_Device.logical(), &allocInfo, nullptr, &bufferMemory) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate buffer memory!");
        }

        vkBindBufferMemory(m_Device.logical(), buffer, bufferMemory, 0);
    }

    void Renderer::copyBuffer(VkBuffer srcBuffer, VkBuffer dstBuffer, VkDeviceSize size)
    {
        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = m_Device.commandPool();
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = 1;

        VkCommandBuffer commandBuffer;
        if (vkAllocateCommandBuffers(m_Device.logical(), &allocInfo, &commandBuffer) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate command buffer!");
        }

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

        if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
            throw std::runtime_error("failed to begin recording command buffer!");
        }

        VkBufferCopy copyRegion{};
        copyRegion.srcOffset = 0; // Optional
        copyRegion.dstOffset = 0; // Optional
        copyRegion.size = size;
        vkCmdCopyBuffer(commandBuffer, srcBuffer, dstBuffer, 1, &copyRegion);

        vkEndCommandBuffer(commandBuffer);

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &commandBuffer;

        vkQueueSubmit(m_Device.graphicsQueue(), 1, &submitInfo, VK_NULL_HANDLE);
        vkQueueWaitIdle(m_Device.graphicsQueue());

        vkFreeCommandBuffers(m_Device.logical(), m_Device.commandPool(), 1, &commandBuffer);
    }

    void Renderer::createCommandBuffers()
    {
        // Make sure we have exactly MAX_FRAMES_IN_FLIGHT slots
        m_CommandBuffers.resize(MAX_FRAMES_IN_FLIGHT);

        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = m_Device.commandPool();
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        // allocate one per frame
        allocInfo.commandBufferCount = static_cast<uint32_t>(m_CommandBuffers.size());

        // pass the pointer to the first element, not &data()
        if (vkAllocateCommandBuffers(m_Device.logical(), &allocInfo, m_CommandBuffers.data()) != VK_SUCCESS) {
            throw std::runtime_error("failed to allocate command buffers!");
        }
    }

    void Renderer::createSyncObjects()
    {
        m_ImageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
        m_RenderFinishedSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
        m_InFlightFences.resize(MAX_FRAMES_IN_FLIGHT);

        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        VkFenceCreateInfo fenceInfo{};
        fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
        // so that the first vkWaitForFences() in drawFrame() passes immediately
        fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            if (vkCreateSemaphore(m_Device.logical(), &semaphoreInfo, nullptr, &m_ImageAvailableSemaphores[i]) != VK_SUCCESS ||
                vkCreateSemaphore(m_Device.logical(), &semaphoreInfo, nullptr, &m_RenderFinishedSemaphores[i]) != VK_SUCCESS ||
                vkCreateFence(m_Device.logical(), &fenceInfo, nullptr, &m_InFlightFences[i]) != VK_SUCCESS)
            {
                throw std::runtime_error("failed to create synchronization objects for a frame!");
            }
        }
    }

    void Renderer::createDepthResources()
    {
        VkFormat depthFormat = findDepthFormat();
        m_Device.createImage(m_SwapChain.getSwapChainExtent().width, m_SwapChain.getSwapChainExtent().height, depthFormat, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_DepthImage, m_DepthImageMemory);
        m_DepthImageView = m_Device.createImageView(m_DepthImage, depthFormat, VK_IMAGE_ASPECT_DEPTH_BIT);
    }

    void Renderer::createUniformBuffers()
    {
        VkDeviceSize bufferSize = sizeof(QVR::UniformBufferObject);
        m_UniformBuffers.resize(MAX_FRAMES_IN_FLIGHT);
        m_UniformBuffersMemory.resize(MAX_FRAMES_IN_FLIGHT);
        m_UniformBuffersMapped.resize(MAX_FRAMES_IN_FLIGHT);

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            createBuffer(bufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, m_UniformBuffers[i], m_UniformBuffersMemory[i]);
            vkMapMemory(m_Device.logical(), m_UniformBuffersMemory[i], 0, bufferSize, 0, &m_UniformBuffersMapped[i]);
        }
    }

    void Renderer::createDescriptorPool()
    {
        std::array<VkDescriptorPoolSize, 3> poolSizes{};

        poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        poolSizes[0].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        poolSizes[1].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSizes[1].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT) * 2;

        poolSizes[2].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSizes[2].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size()); // = 3
        poolInfo.pPoolSizes = poolSizes.data();

        poolInfo.maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT) * 3;

        if (vkCreateDescriptorPool(
            m_Device.logical(),
            &poolInfo,
            nullptr,
            &m_DescriptorPool) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create descriptor pool!");
        }
    }

    void Renderer::createDescriptorSets()
    {
     
        std::vector<VkDescriptorSetLayout> uboLayouts(
            MAX_FRAMES_IN_FLIGHT,
            m_DescriptorSetLayout_UBO
        );

        VkDescriptorSetAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
        allocInfo.descriptorPool = m_DescriptorPool;
        allocInfo.descriptorSetCount = static_cast<uint32_t>(uboLayouts.size());
        allocInfo.pSetLayouts = uboLayouts.data();

        m_DescriptorSets_UBO.resize(MAX_FRAMES_IN_FLIGHT);
        if (vkAllocateDescriptorSets(
            m_Device.logical(),
            &allocInfo,
            m_DescriptorSets_UBO.data()
        ) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to allocate UBO descriptor sets!");
        }

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            VkDescriptorBufferInfo bufferInfo{};
            bufferInfo.buffer = m_UniformBuffers[i];
            bufferInfo.offset = 0;
            bufferInfo.range = sizeof(UniformBufferObject);

            VkWriteDescriptorSet uboWrite{};
            uboWrite.sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
            uboWrite.dstSet = m_DescriptorSets_UBO[i];
            uboWrite.dstBinding = 0; // binding 0 in set 0
            uboWrite.dstArrayElement = 0;
            uboWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            uboWrite.descriptorCount = 1;
            uboWrite.pBufferInfo = &bufferInfo;

            vkUpdateDescriptorSets(
                m_Device.logical(),
                1, &uboWrite,
                0, nullptr
            );
        }

    }

    void Renderer::createLightingDescriptors() {
        // allocate one set per frame
        std::vector<VkDescriptorSetLayout> layouts(
            MAX_FRAMES_IN_FLIGHT,
            m_LightingSetLayout
        );
        VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
        allocInfo.descriptorPool = m_DescriptorPool;
        allocInfo.descriptorSetCount = MAX_FRAMES_IN_FLIGHT;
        allocInfo.pSetLayouts = layouts.data();

        m_LightingDescriptorSets.resize(m_SwapChain.getImageViews().size());
        vkAllocateDescriptorSets(
            m_Device.logical(),
            &allocInfo,
            m_LightingDescriptorSets.data()
        );

        // write each G-Buffer view+sampler
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {
            VkDescriptorImageInfo dii{};
            dii.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            dii.imageView = m_SwapChain.getGBufferImageViews()[i];
            dii.sampler = m_SwapChain.getGBufferSampler();

            VkWriteDescriptorSet write{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            write.dstSet = m_LightingDescriptorSets[i];
            write.dstBinding = 0;
            write.descriptorCount = 1;
            write.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
            write.pImageInfo = &dii;

            vkUpdateDescriptorSets(
                m_Device.logical(),
                1, &write,
                0, nullptr
            );
        }
    }


    void Renderer::createLightningPassPipeline() {
        //
        // 1) Load and create shader modules
        //
        auto fsLight = readFile("shaders/lighting.frag.spv");
        auto fsFullScreen = readFile("shaders/fullscreen.vert.spv");

        VkShaderModule vertShaderModule = createShaderModule(fsFullScreen);
        VkShaderModule fragShaderModule = createShaderModule(fsLight);

        VkPipelineShaderStageCreateInfo vertStage{};
        vertStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertStage.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertStage.module = vertShaderModule;
        vertStage.pName = "main";

        VkPipelineShaderStageCreateInfo fragStage{};
        fragStage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragStage.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragStage.module = fragShaderModule;
        fragStage.pName = "main";

        VkPipelineShaderStageCreateInfo shaderStages[] = { vertStage, fragStage };

        //
        // 2) Vertex input: none (we’ll draw a 3‐vertex full‐screen triangle via gl_VertexIndex)
        //
        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount = 0;
        vertexInput.pVertexBindingDescriptions = nullptr;
        vertexInput.vertexAttributeDescriptionCount = 0;
        vertexInput.pVertexAttributeDescriptions = nullptr;

        //
        // 3) Input assembly: draw a triangle list
        //
        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssembly.primitiveRestartEnable = VK_FALSE;

        //
        // 4) Viewport / scissor (dynamic, or we can bake in a static one)
        //
        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(m_SwapChain.getSwapChainExtent().width);
        viewport.height = static_cast<float>(m_SwapChain.getSwapChainExtent().height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        VkRect2D scissor{};
        scissor.offset = { 0, 0 };
        scissor.extent = m_SwapChain.getSwapChainExtent();

        VkPipelineViewportStateCreateInfo vpState{};
        vpState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        vpState.viewportCount = 1;
        vpState.pViewports = &viewport;
        vpState.scissorCount = 1;
        vpState.pScissors = &scissor;

        //
        // 5) Rasterizer (no culling needed for full‐screen)
        //
        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.depthClampEnable = VK_FALSE;
        rasterizer.rasterizerDiscardEnable = VK_FALSE;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.lineWidth = 1.0f;
        rasterizer.cullMode = VK_CULL_MODE_NONE;
        rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterizer.depthBiasEnable = VK_FALSE;

        //
        // 6) Multisampling (disabled)
        //
        VkPipelineMultisampleStateCreateInfo multisampling{};
        multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampling.sampleShadingEnable = VK_FALSE;
        multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        //
        // 7) No depth/stencil for lighting pass
        //
        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = VK_FALSE;
        depthStencil.depthWriteEnable = VK_FALSE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_ALWAYS;
        depthStencil.depthBoundsTestEnable = VK_FALSE;
        depthStencil.stencilTestEnable = VK_FALSE;

        //
        // 8) Color blending: just write the final color
        //
        VkPipelineColorBlendAttachmentState colorBlendAttachment{};
        colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT
            | VK_COLOR_COMPONENT_G_BIT
            | VK_COLOR_COMPONENT_B_BIT
            | VK_COLOR_COMPONENT_A_BIT;
        colorBlendAttachment.blendEnable = VK_FALSE;

        VkPipelineColorBlendStateCreateInfo colorBlending{};
        colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlending.logicOpEnable = VK_FALSE;
        colorBlending.attachmentCount = 1;
        colorBlending.pAttachments = &colorBlendAttachment;

        //
        // 9) Finally, assemble the pipeline create info
        //
        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = shaderStages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &vpState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisampling;
        pipelineInfo.pDepthStencilState = &depthStencil;
        pipelineInfo.pColorBlendState = &colorBlending;
        pipelineInfo.pDynamicState = nullptr;  // we baked in viewport/scissor

        // **Use the same pipeline layout** (which already has set0, set1, set2)
        pipelineInfo.layout = m_PipelineLayout;

        // **IMPORTANT**: this pipeline targets subpass 1 of your render pass
        pipelineInfo.renderPass = m_RenderPass;
        pipelineInfo.subpass = 1;  // <-- second subpass (lighting)

        pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
        pipelineInfo.basePipelineIndex = -1;

        if (vkCreateGraphicsPipelines(
            m_Device.logical(),
            VK_NULL_HANDLE,
            1,
            &pipelineInfo,
            nullptr,
            &m_LightingPipeline) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create lighting pipeline!");
        }

        // Clean up shader modules
        vkDestroyShaderModule(m_Device.logical(), fragShaderModule, nullptr);
        vkDestroyShaderModule(m_Device.logical(), vertShaderModule, nullptr);
    }



    uint32_t Renderer::findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties)
    {
        VkPhysicalDeviceMemoryProperties memProperties;
        vkGetPhysicalDeviceMemoryProperties(m_Device.physical(), &memProperties);
        for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++) {
            if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties) {
                return i;
            }
        }
        throw std::runtime_error("failed to find suitable memory type!");
    }

    VkFormat Renderer::findDepthFormat()
    {
        return findSupportedFormat(
            { VK_FORMAT_D32_SFLOAT, VK_FORMAT_D24_UNORM_S8_UINT, VK_FORMAT_D16_UNORM_S8_UINT },
            VK_IMAGE_TILING_OPTIMAL,
            VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
        ); 
    }

    VkFormat Renderer::findSupportedFormat(const std::vector<VkFormat>& candidates, VkImageTiling tiling, VkFormatFeatureFlags features)
    {
        for (VkFormat format : candidates) {
            VkFormatProperties props;
            vkGetPhysicalDeviceFormatProperties(m_Device.physical(), format, &props);

            if (tiling == VK_IMAGE_TILING_LINEAR && (props.linearTilingFeatures & features) == features) {
                return format;
            }
            else if (tiling == VK_IMAGE_TILING_OPTIMAL && (props.optimalTilingFeatures & features) == features) {
                return format;
            }
        }

        throw std::runtime_error("failed to find supported format!");
    }

    void QVR::Renderer::recordCommandBuffer(
        VkCommandBuffer            commandBuffer,
        uint32_t                   imageIndex,
        const std::vector<Model*>& models)
    {
        // 1) Begin command buffer
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = 0;
        beginInfo.pInheritanceInfo = nullptr;

        if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
            throw std::runtime_error("failed to begin recording command buffer!");
        }

        // 2) Begin the (two-subpass) render pass
        VkRenderPassBeginInfo rpInfo{};
        rpInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        rpInfo.renderPass = m_RenderPass;
        rpInfo.framebuffer = m_SwapChain.getFramebuffers()[imageIndex];
        rpInfo.renderArea.offset = { 0, 0 };
        rpInfo.renderArea.extent = m_SwapChain.getSwapChainExtent();

        // We have 3 attachments (in exactly this order):
        //   [0] = swapchain color (final lighting output)
        //   [1] = G-Buffer (written in Subpass 0, read in Subpass 1)
        //   [2] = depth (for Subpass 0)
        std::array<VkClearValue, 3> clearValues{};
        // [0] Clear swapchain to black (Subpass 1 will write into it)
        clearValues[0].color = { { 0.0f, 0.0f, 0.0f, 1.0f } };
        // [1] Clear G-Buffer to (0,0,0,0)
        clearValues[1].color = { { 0.0f, 0.0f, 0.0f, 0.0f } };
        // [2] Clear depth to 1.0
        clearValues[2].depthStencil = { 1.0f, 0 };

        rpInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
        rpInfo.pClearValues = clearValues.data();

        vkCmdBeginRenderPass(
            commandBuffer,
            &rpInfo,
            VK_SUBPASS_CONTENTS_INLINE
        );

        //
        // ─── Subpass 0: GEOMETRY PASS (writes into G-Buffer and depth) ─────────────
        //

        // 3) Bind geometry pipeline (writes world‐pos/normal/albedo into Attachment 1)
        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_GraphicsPipeline
        );

        // 4) Because m_GraphicsPipeline was created with DYNAMIC viewport & scissor,
        //    we must set them here for Subpass 0:
        VkViewport vp{};
        vp.x = 0.0f;
        vp.y = 0.0f;
        vp.width = static_cast<float>(m_SwapChain.getSwapChainExtent().width);
        vp.height = static_cast<float>(m_SwapChain.getSwapChainExtent().height);
        vp.minDepth = 0.0f;
        vp.maxDepth = 1.0f;
        vkCmdSetViewport(commandBuffer, 0, 1, &vp);

        VkRect2D sc{};
        sc.offset = { 0, 0 };
        sc.extent = m_SwapChain.getSwapChainExtent();
        vkCmdSetScissor(commandBuffer, 0, 1, &sc);

        // 5) Bind UBO (set 0) for camera/matrices in Subpass 0:
        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_PipelineLayout,              // layout used by m_GraphicsPipeline
            /*firstSet=*/0,
            /*descriptorSetCount=*/1,
            &m_DescriptorSets_UBO[imageIndex],
            /*dynamicOffsetCount=*/0,
            nullptr
        );

        // 6) Draw all models. Each model->draw() should bind its own material descriptors (set 1).
        for (auto& mdl : models) {
            // Push‐constant: model matrix (assumed 4x4 glm::mat4 at offset 0)
            vkCmdPushConstants(
                commandBuffer,
                m_PipelineLayout,
                VK_SHADER_STAGE_VERTEX_BIT,
                /*offset=*/0,
                sizeof(glm::mat4),
                &mdl->getModelMatrixRef()
            );

            // The model’s draw() call should bind set 1 = material‐descriptor, then draw meshes:
            mdl->draw(commandBuffer, m_PipelineLayout);
        }

        // 7) Advance to Subpass 1 (Lighting). Vulkan automatically transitions:
        //    Attachment 1: COLOR_ATTACHMENT_OPTIMAL → SHADER_READ_ONLY_OPTIMAL
        vkCmdNextSubpass(commandBuffer, VK_SUBPASS_CONTENTS_INLINE);

        //
        // ─── Subpass 1: LIGHTING PASS (reads G-Buffer via subpassLoad) ─────────────────
        //

        // 8) Bind lighting pipeline (full-screen pass, reads from Attachment 1)
        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_LightingPipeline
        );

        // 9) (Optional) Set viewport & scissor again if m_LightingPipeline uses DYNAMIC state:
        //    If your lighting pipeline was created without dynamic state (i.e. baked viewport/scissor),
        //    you can skip this block. Otherwise, un-comment these lines:
        /*
        vkCmdSetViewport(commandBuffer, 0, 1, &vp);
        vkCmdSetScissor(commandBuffer, 0, 1, &sc);
        */

        // 10) Bind G-Buffer sampler (set 2) in Subpass 1:
        //     We assume m_LightingDescriptorSets[imageIndex] holds a VkDescriptorSet at set 2
        //     describing a combined‐image‐sampler whose imageView points to the G-Buffer (Attachment 1).
        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_PipelineLayout,               // same layout: set 2 slot must exist in m_PipelineLayout
            /*firstSet=*/2,
            /*descriptorSetCount=*/1,
            &m_LightingDescriptorSets[imageIndex],
            /*dynamicOffsetCount=*/0,
            nullptr
        );

        // 11) Draw a full‐screen triangle (3 vertices). The fragment shader will call subpassLoad()
        //     on "layout(input_attachment_index = 0) uniform subpassInput gBuffer;" to fetch from Attachment 1.
        vkCmdDraw(
            commandBuffer,
            /*vertexCount=*/3,
            /*instanceCount=*/1,
            /*firstVertex=*/0,
            /*firstInstance=*/0
        );

        // 12) End render pass (both subpasses done)
        vkCmdEndRenderPass(commandBuffer);

        // 13) End command buffer
        if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
            throw std::runtime_error("failed to record command buffer!");
        }
    }





    void Renderer::updateUniformBuffer(uint32_t currentImage, Camera& camera)
    {
        UniformBufferObject ubo{};

        ubo.view = camera.GetViewMatrix();

        ubo.proj = camera.GetProjectionMatrix(m_SwapChain.getSwapChainExtent().width
            / (float)m_SwapChain.getSwapChainExtent().height);



        memcpy(m_UniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
    }

    // -----------------------------------------------------------------------------
// In Renderer.cpp:
//
    void QVR::Renderer::createRenderPass()
    {
        //
        // 1) Describe Attachment 0 = Swapchain Color (final lighting output)
        //
        VkAttachmentDescription colorAttachment{};
        colorAttachment.format = m_SwapChain.getSwapChainImageFormat();
        colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        //
        // 2) Describe Attachment 1 = G‐Buffer (single offscreen color image)
        //
        VkAttachmentDescription gbufferAttachment{};
        gbufferAttachment.format = m_SwapChain.getSwapChainImageFormat();
        gbufferAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        gbufferAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        gbufferAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        gbufferAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        gbufferAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        gbufferAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        // At the end of Subpass 0 we want to read this in Subpass 1:
        gbufferAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        //
        // 3) Describe Attachment 2 = Depth
        //
        VkAttachmentDescription depthAttachment{};
        depthAttachment.format = findDepthFormat();
        depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        //
        // 4) Put all three attachments into one array, in this exact order:
        //    [0] = swapchain color, [1] = G‐Buffer, [2] = depth
        //
        std::array<VkAttachmentDescription, 3> attachments = {
            colorAttachment,
            gbufferAttachment,
            depthAttachment
        };

        //
        // 5) Subpass 0 (Geometry Pass): 
        //    - Writes to Attachment 1 (G‐Buffer) as COLOR_ATTACHMENT_OPTIMAL
        //    - Writes depth to Attachment 2
        //
        VkAttachmentReference gbufferColorRef{};
        gbufferColorRef.attachment = 1;
        gbufferColorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkAttachmentReference depthRef{};
        depthRef.attachment = 2;
        depthRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        VkSubpassDescription subpassGeom{};
        subpassGeom.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpassGeom.colorAttachmentCount = 1;
        subpassGeom.pColorAttachments = &gbufferColorRef;   // Write G‐Buffer
        subpassGeom.pDepthStencilAttachment = &depthRef;          // Write depth
        subpassGeom.inputAttachmentCount = 0;
        subpassGeom.pInputAttachments = nullptr;
        subpassGeom.preserveAttachmentCount = 0;
        subpassGeom.pPreserveAttachments = nullptr;

        //
        // 6) Subpass 1 (Lighting Pass):
        //    - Reads Attachment 1 (G‐Buffer) as SHADER_READ_ONLY_OPTIMAL (input attachment)
        //    - Writes its final color to Attachment 0 (swapchain) as COLOR_ATTACHMENT_OPTIMAL
        //
        VkAttachmentReference finalColorRef{};
        finalColorRef.attachment = 0;
        finalColorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        VkAttachmentReference gbufferInputRef{};
        gbufferInputRef.attachment = 1;
        gbufferInputRef.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkSubpassDescription subpassLight{};
        subpassLight.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        // (a) Output → swapchain color
        subpassLight.colorAttachmentCount = 1;
        subpassLight.pColorAttachments = &finalColorRef;
        // (b) No depth/stencil in lighting
        subpassLight.pDepthStencilAttachment = nullptr;
        // (c) Input attachments → G‐Buffer
        subpassLight.inputAttachmentCount = 1;
        subpassLight.pInputAttachments = &gbufferInputRef;
        subpassLight.preserveAttachmentCount = 0;
        subpassLight.pPreserveAttachments = nullptr;

        //
        // 7) Subpass dependencies:
        //    a) External → Subpass 0 (initial layout transitions)
        //    b) Subpass 0 → Subpass 1 (G‐Buffer transition)
        //
        VkSubpassDependency externalToGeom{};
        externalToGeom.srcSubpass = VK_SUBPASS_EXTERNAL;
        externalToGeom.dstSubpass = 0;
        externalToGeom.srcStageMask = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT;
        externalToGeom.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;
        externalToGeom.srcAccessMask = VK_ACCESS_MEMORY_READ_BIT;
        externalToGeom.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
            VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        externalToGeom.dependencyFlags = 0;

        VkSubpassDependency geomToLight{};
        geomToLight.srcSubpass = 0;
        geomToLight.dstSubpass = 1;
        geomToLight.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        geomToLight.srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        geomToLight.dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        geomToLight.dstAccessMask = VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
        geomToLight.dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

        std::array<VkSubpassDependency, 2> dependencies = {
            externalToGeom,
            geomToLight
        };

        //
        // 8) Create the RenderPass
        //
        VkRenderPassCreateInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        renderPassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
        renderPassInfo.pAttachments = attachments.data();
        // two subpasses:
        std::array<VkSubpassDescription, 2> subpasses = { subpassGeom, subpassLight };
        renderPassInfo.subpassCount = static_cast<uint32_t>(subpasses.size());
        renderPassInfo.pSubpasses = subpasses.data();
        // dependencies:
        renderPassInfo.dependencyCount = static_cast<uint32_t>(dependencies.size());
        renderPassInfo.pDependencies = dependencies.data();

        if (vkCreateRenderPass(
            m_Device.logical(),
            &renderPassInfo,
            nullptr,
            &m_RenderPass) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create render pass!");
        }
    }







    void Renderer::createDescriptorSetLayout()
    {
        VkDescriptorSetLayoutBinding uboBinding{};
        uboBinding.binding = 0;
        uboBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        uboBinding.descriptorCount = 1;
        uboBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        uboBinding.pImmutableSamplers = nullptr;

        VkDescriptorSetLayoutCreateInfo uboLayoutInfo{};
        uboLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        uboLayoutInfo.bindingCount = 1;
        uboLayoutInfo.pBindings = &uboBinding;

        vkCreateDescriptorSetLayout(
            m_Device.logical(),
            &uboLayoutInfo,
            nullptr,
            &m_DescriptorSetLayout_UBO
        );


        VkDescriptorSetLayoutBinding texBinding{};
        texBinding.binding = 0;
        texBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        texBinding.descriptorCount = 1;                            // diffuse
        texBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        texBinding.pImmutableSamplers = nullptr;

        VkDescriptorSetLayoutBinding gbufBinding{};
        gbufBinding.binding = 1;
        gbufBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        gbufBinding.descriptorCount = 1;                            // (optional) normal/depth
        gbufBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        std::array<VkDescriptorSetLayoutBinding, 2> texBindings = {
            texBinding,
            gbufBinding
        };

        VkDescriptorSetLayoutCreateInfo texLayoutInfo{};
        texLayoutInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        texLayoutInfo.bindingCount = static_cast<uint32_t>(texBindings.size());
        texLayoutInfo.pBindings = texBindings.data();

        vkCreateDescriptorSetLayout(
            m_Device.logical(),
            &texLayoutInfo,
            nullptr,
            &m_DescriptorSetLayout_Textures
        );


        VkDescriptorSetLayoutBinding lightingBinding{};
        lightingBinding.binding = 0;
        lightingBinding.descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        lightingBinding.descriptorCount = 1;
        lightingBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        lightingBinding.pImmutableSamplers = nullptr;

        VkDescriptorSetLayoutCreateInfo lightingInfo{};
        lightingInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        lightingInfo.bindingCount = 1;
        lightingInfo.pBindings = &lightingBinding;

        vkCreateDescriptorSetLayout(
            m_Device.logical(),
            &lightingInfo,
            nullptr,
            &m_LightingSetLayout
        );

        std::array<VkDescriptorSetLayout, 3> setLayouts = {
    m_DescriptorSetLayout_UBO,
		m_DescriptorSetLayout_Textures,
            m_LightingSetLayout
        };

        VkPushConstantRange pcRange{};
        pcRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        pcRange.offset = 0;
        pcRange.size = sizeof(glm::mat4);

        VkPipelineLayoutCreateInfo pipelineLayoutInfo{};
        pipelineLayoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        pipelineLayoutInfo.setLayoutCount = static_cast<uint32_t>(setLayouts.size());
        pipelineLayoutInfo.pSetLayouts = setLayouts.data();
        pipelineLayoutInfo.pushConstantRangeCount = 1;
        pipelineLayoutInfo.pPushConstantRanges = &pcRange;

        if (vkCreatePipelineLayout(
            m_Device.logical(),
            &pipelineLayoutInfo,
            nullptr,
            &m_PipelineLayout
        ) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create pipeline layout!");
        }

    }


    void Renderer::createGraphicsPipeline()
    {
        // Load shaders
        auto vertShaderCode = readFile("shaders/shader.vert.spv");
        auto fragShaderCode = readFile("shaders/shader.frag.spv");

        // Create shader modules
        VkShaderModule vertShaderModule = createShaderModule(vertShaderCode);
        VkShaderModule fragShaderModule = createShaderModule(fragShaderCode);

        VkPipelineShaderStageCreateInfo vertShaderStageInfo{};
        vertShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertShaderStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;

        vertShaderStageInfo.module = vertShaderModule;
        vertShaderStageInfo.pName = "main";

        VkPipelineShaderStageCreateInfo fragShaderStageInfo{};
        fragShaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragShaderStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragShaderStageInfo.module = fragShaderModule;
        fragShaderStageInfo.pName = "main";

        VkPipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

        // Fixed functions
        std::vector<VkDynamicState> dynamicStates =
        {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR
        };


        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
        dynamicState.pDynamicStates = dynamicStates.data();

        auto bindingDescription = Vertex::getBindingDescription();
        auto attributeDescriptions = Vertex::getAttributeDescriptions();

        // Vertex input for shader
        VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
        vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInputInfo.vertexBindingDescriptionCount = 1;
        vertexInputInfo.pVertexBindingDescriptions = &bindingDescription; // Optional
        vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size());
        vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data(); // Optional

        // Input assembly
        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssembly.primitiveRestartEnable = VK_FALSE;

        // Viewport
        VkViewport viewport{};
        viewport.x = 0.0f;
        viewport.y = 0.0f;
        viewport.width = static_cast<float>(m_SwapChain.getSwapChainExtent().width);
        viewport.height = static_cast<float>(m_SwapChain.getSwapChainExtent().height);
        viewport.minDepth = 0.0f;
        viewport.maxDepth = 1.0f;

        //Cuts out the rest of the screen
        VkRect2D scissor{};
        scissor.offset = { 0, 0 };
        scissor.extent = m_SwapChain.getSwapChainExtent();

        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.pViewports = &viewport;
        viewportState.scissorCount = 1;
        viewportState.pScissors = &scissor;

        // Rasterizer
        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.depthClampEnable = VK_FALSE;
        rasterizer.rasterizerDiscardEnable = VK_FALSE;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.lineWidth = 1.0f;
        rasterizer.cullMode = VK_CULL_MODE_BACK_BIT;
        rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;

        rasterizer.depthBiasEnable = VK_FALSE;

        //Depth bias is disabled but I still like to specify it incase I enabe it later
        rasterizer.depthBiasConstantFactor = 0.0f; // Optional
        rasterizer.depthBiasClamp = 0.0f; // Optional
        rasterizer.depthBiasSlopeFactor = 0.0f; // Optional

        // Multisampling (disabled for now)
        VkPipelineMultisampleStateCreateInfo multisampling{};
        multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampling.sampleShadingEnable = VK_FALSE;
        multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;


        // Color blending
        VkPipelineColorBlendAttachmentState colorBlendAttachment{};
        colorBlendAttachment.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        colorBlendAttachment.blendEnable = VK_FALSE;
        colorBlendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_ONE; // Optional
        colorBlendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ZERO; // Optional
        colorBlendAttachment.colorBlendOp = VK_BLEND_OP_ADD; // Optional
        colorBlendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE; // Optional
        colorBlendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ZERO; // Optional
        colorBlendAttachment.alphaBlendOp = VK_BLEND_OP_ADD; // Optional


        std::array<VkPipelineColorBlendAttachmentState, 1> blendAttachments = {
			colorBlendAttachment
			};
      
        VkPipelineColorBlendStateCreateInfo colorBlending{};
        colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlending.logicOpEnable = VK_FALSE;
        colorBlending.logicOp = VK_LOGIC_OP_COPY; // Optional
        colorBlending.attachmentCount = static_cast<uint32_t>(blendAttachments.size());
        colorBlending.pAttachments = blendAttachments.data();

        // Pipeline layout
        std::array<VkDescriptorSetLayout, 2> setLayouts = {
        m_DescriptorSetLayout_UBO,      // set = 0
        m_DescriptorSetLayout_Textures  // set = 1
        };

        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = VK_TRUE;
        depthStencil.depthWriteEnable = VK_TRUE;

        depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

        depthStencil.depthBoundsTestEnable = VK_FALSE;
        depthStencil.minDepthBounds = 0.0f; // Optional
        depthStencil.maxDepthBounds = 1.0f; // Optional

        depthStencil.stencilTestEnable = VK_FALSE;
        depthStencil.front = {}; // Optional
        depthStencil.back = {}; // Optional





        // 5) Create the graphics pipeline
        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = shaderStages;

        pipelineInfo.pVertexInputState = &vertexInputInfo;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisampling;
        pipelineInfo.pDepthStencilState = &depthStencil; // Optional
        pipelineInfo.pColorBlendState = &colorBlending;
        pipelineInfo.pDynamicState = &dynamicState; // Optional

        pipelineInfo.layout = m_PipelineLayout;

        pipelineInfo.renderPass = m_RenderPass;
        pipelineInfo.subpass = 0;

        pipelineInfo.basePipelineHandle = VK_NULL_HANDLE; // Optional
        pipelineInfo.basePipelineIndex = -1; // Optional

        if (vkCreateGraphicsPipelines(m_Device.logical(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &m_GraphicsPipeline) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create graphics pipeline!");
        }

        vkDestroyShaderModule(m_Device.logical(), fragShaderModule, nullptr);
        vkDestroyShaderModule(m_Device.logical(), vertShaderModule, nullptr);
    }


} // namespace QVR
