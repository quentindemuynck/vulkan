#include "Renderer.h"

#include "Light.h"

namespace QVR {

    Renderer::Renderer(Device& device, SwapChain& swapChain, bool& m_FrameBufferResized)
		: m_Device(device), m_SwapChain(swapChain), m_FramebufferResized(m_FrameBufferResized)
    {

        createRenderPass();
        createDescriptorSetLayout();
        createPipelines();
        createDepthResources();

        m_SwapChain.setDepthResources(&m_DepthImage, &m_DepthImageMemory, &m_DepthImageView);
        m_SwapChain.createFramebuffers(m_RenderPass);
        m_SwapChain.setDepthRecreateCallback([this]() {
            createDepthResources();
            });

        createUniformBuffers();
        createDescriptorPool();
        createDescriptorSets();
        //createLightingDescriptors();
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

            vkDestroyBuffer(m_Device.logical(), m_InverseUniformBuffers[i], nullptr);
            vkFreeMemory(m_Device.logical(), m_InverseUniformBuffersMemory[i], nullptr);

            vkDestroySemaphore(m_Device.logical(), m_ImageAvailableSemaphores[i], nullptr);
            vkDestroySemaphore(m_Device.logical(), m_RenderFinishedSemaphores[i], nullptr);
            vkDestroyFence(m_Device.logical(), m_InFlightFences[i], nullptr);
        }

        if (m_LightingPipeline)
        {
            vkDestroyPipeline(m_Device.logical(), m_LightingPipeline, nullptr);
            m_LightingPipeline = VK_NULL_HANDLE;
        }

        if (m_GbufferPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(m_Device.logical(), m_GbufferPipeline, nullptr);
            m_GbufferPipeline = VK_NULL_HANDLE;
        }

        if (m_DepthPrepassPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(m_Device.logical(), m_DepthPrepassPipeline, nullptr);
            m_DepthPrepassPipeline = VK_NULL_HANDLE;
        }

        if (m_BlittingPipeline != VK_NULL_HANDLE) {
            vkDestroyPipeline(m_Device.logical(), m_BlittingPipeline, nullptr);
            m_BlittingPipeline = VK_NULL_HANDLE;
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

        for (size_t i = 0; i < m_LightCountUBOs.size(); i++)
        {
            if (m_LightCountUBOMap[i] != nullptr)
            {
                vkUnmapMemory(m_Device.logical(), m_LightCountUBOMem[i]);
                m_LightCountUBOMap[i] = nullptr;
            }

            if (m_LightCountUBOs[i] != VK_NULL_HANDLE)
            {
                vkDestroyBuffer(m_Device.logical(), m_LightCountUBOs[i], nullptr);
                m_LightCountUBOs[i] = VK_NULL_HANDLE;
            }

            if (m_LightCountUBOMem[i] != VK_NULL_HANDLE)
            {
                vkFreeMemory(m_Device.logical(), m_LightCountUBOMem[i], nullptr);
                m_LightCountUBOMem[i] = VK_NULL_HANDLE;
            }
        }

        m_LightCountUBOs.clear();
        m_LightCountUBOMem.clear();
        m_LightCountUBOMap.clear();


        if (m_LightSSBO != VK_NULL_HANDLE)
        {
            vkDestroyBuffer(m_Device.logical(), m_LightSSBO, nullptr);
            m_LightSSBO = VK_NULL_HANDLE;
        }

        if (m_LightSSBOMemory != VK_NULL_HANDLE)
        {
            vkFreeMemory(m_Device.logical(), m_LightSSBOMemory, nullptr);
            m_LightSSBOMemory = VK_NULL_HANDLE;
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

        updateLights(currentFrame);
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

    VkPipeline Renderer::createGeneralPipeline(
        const std::string& vertPath,
        const std::string& fragPath,
        VkPipelineLayout       pipelineLayout,
        VkRenderPass           renderPass,
        uint32_t               subpassIndex,
        bool                   bakeStaticViewport,   
        bool                   enableDepthTest,
        bool                   enableDepthWrite,
        const std::vector<VkPipelineColorBlendAttachmentState>& blendAttachments,
        const std::vector<VkVertexInputBindingDescription>& bindingDescs,
        const std::vector<VkVertexInputAttributeDescription>& attributeDescs,
        bool cull
    ) {
        // 1) Load SPIR-V from disk and create shader modules
        auto vertCode = readFile(vertPath);
        auto fragCode = readFile(fragPath);

        VkShaderModule vertModule = createShaderModule(vertCode);
        VkShaderModule fragModule = createShaderModule(fragCode);

        VkPipelineShaderStageCreateInfo vertStageInfo{};
        vertStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        vertStageInfo.stage = VK_SHADER_STAGE_VERTEX_BIT;
        vertStageInfo.module = vertModule;
        vertStageInfo.pName = "main";

        VkPipelineShaderStageCreateInfo fragStageInfo{};
        fragStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        fragStageInfo.stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        fragStageInfo.module = fragModule;
        fragStageInfo.pName = "main";

        std::array<VkPipelineShaderStageCreateInfo, 2> shaderStages = {
            vertStageInfo, fragStageInfo
        };

        // 2) Vertex‐input setup (could be empty for fullscreen pass)
        VkPipelineVertexInputStateCreateInfo vertexInputInfo{};
        vertexInputInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInputInfo.vertexBindingDescriptionCount = static_cast<uint32_t>(bindingDescs.size());
        vertexInputInfo.pVertexBindingDescriptions = bindingDescs.empty() ? nullptr : bindingDescs.data();
        vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescs.size());
        vertexInputInfo.pVertexAttributeDescriptions = attributeDescs.empty() ? nullptr : attributeDescs.data();

        // 3) Input‐assembly: always triangle list (you can modify if you need patches/lines, etc.)
        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
        inputAssembly.primitiveRestartEnable = VK_FALSE;

        // 4) Viewport / Scissor
        VkPipelineViewportStateCreateInfo viewportState{};
        VkViewport               viewport{};
        VkRect2D                 scissor{};

        std::vector<VkDynamicState> dynamicStates;
        VkPipelineDynamicStateCreateInfo dynamicStateInfo{};
        if (bakeStaticViewport) {
            viewport.x = 0.0f;
            viewport.y = 0.0f;
            viewport.width = static_cast<float>(m_SwapChain.getSwapChainExtent().width);
            viewport.height = static_cast<float>(m_SwapChain.getSwapChainExtent().height);
            viewport.minDepth = 0.0f;
            viewport.maxDepth = 1.0f;

            scissor.offset = { 0,0 };
            scissor.extent = m_SwapChain.getSwapChainExtent();

            viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
            viewportState.viewportCount = 1;
            viewportState.pViewports = &viewport;
            viewportState.scissorCount = 1;
            viewportState.pScissors = &scissor;
            // no dynamic states in this path:
            viewportState.flags = 0;
            dynamicStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
            dynamicStateInfo.dynamicStateCount = 0;
            dynamicStateInfo.pDynamicStates = nullptr;
        }
        else {
            // dynamic viewport + scissor
            viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
            viewportState.viewportCount = 1;
            viewportState.pViewports = nullptr; // set at draw time
            viewportState.scissorCount = 1;
            viewportState.pScissors = nullptr;

            dynamicStates = {
                VK_DYNAMIC_STATE_VIEWPORT,
                VK_DYNAMIC_STATE_SCISSOR
            };
            dynamicStateInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
            dynamicStateInfo.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
            dynamicStateInfo.pDynamicStates = dynamicStates.data();
        }

        // 5) Rasterizer (always fill + cull back faces here)
        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.depthClampEnable = VK_FALSE;
        rasterizer.rasterizerDiscardEnable = VK_FALSE;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.lineWidth = 1.0f;
        rasterizer.cullMode = cull ? VK_CULL_MODE_BACK_BIT : VK_CULL_MODE_NONE;
        rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterizer.depthBiasEnable = VK_FALSE;
        rasterizer.depthBiasConstantFactor = 0.0f;
        rasterizer.depthBiasClamp = 0.0f;
        rasterizer.depthBiasSlopeFactor = 0.0f;

        // 6) Multisampling (off by default)
        VkPipelineMultisampleStateCreateInfo multisampling{};
        multisampling.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisampling.sampleShadingEnable = VK_FALSE;
        multisampling.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        // 7) Depth‐stencil state
        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = enableDepthTest ? VK_TRUE : VK_FALSE;
        depthStencil.depthWriteEnable = enableDepthWrite ? VK_TRUE : VK_FALSE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
        depthStencil.depthBoundsTestEnable = VK_FALSE;
        depthStencil.stencilTestEnable = VK_FALSE;

        // 8) Color blending (we take whatever blend attachments you pass in)
        VkPipelineColorBlendStateCreateInfo colorBlending{};
        colorBlending.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlending.logicOpEnable = VK_FALSE;
        colorBlending.logicOp = VK_LOGIC_OP_COPY;
        colorBlending.attachmentCount = static_cast<uint32_t>(blendAttachments.size());
        colorBlending.pAttachments = blendAttachments.empty() ? nullptr : blendAttachments.data();
        colorBlending.blendConstants[0] = 0.0f;
        colorBlending.blendConstants[1] = 0.0f;
        colorBlending.blendConstants[2] = 0.0f;
        colorBlending.blendConstants[3] = 0.0f;

        // 9) Finally, assemble the pipeline create info
        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.stageCount = static_cast<uint32_t>(shaderStages.size());
        pipelineInfo.pStages = shaderStages.data();
        pipelineInfo.pVertexInputState = &vertexInputInfo;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisampling;
        pipelineInfo.pDepthStencilState = &depthStencil;
        pipelineInfo.pColorBlendState = &colorBlending;
        pipelineInfo.pDynamicState = bakeStaticViewport ? nullptr : &dynamicStateInfo;
        pipelineInfo.layout = pipelineLayout;
        pipelineInfo.renderPass = renderPass;
        pipelineInfo.subpass = subpassIndex;
        pipelineInfo.basePipelineHandle = VK_NULL_HANDLE;
        pipelineInfo.basePipelineIndex = -1;

        VkPipeline newPipeline;
        if (vkCreateGraphicsPipelines(
            m_Device.logical(),
            VK_NULL_HANDLE,
            1,
            &pipelineInfo,
            nullptr,
            &newPipeline) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create a general pipeline!");
        }

        // 10) Clean up shader modules
        vkDestroyShaderModule(m_Device.logical(), fragModule, nullptr);
        vkDestroyShaderModule(m_Device.logical(), vertModule, nullptr);

        return newPipeline;
    }

    void Renderer::createPipelines()
    {
        //
        // 1) DEPTH‐ONLY PREPASS (Subpass 0)
        //

        std::vector<VkPipelineColorBlendAttachmentState> noColorAtt;
        auto bindingDesc = Vertex::getBindingDescription();
        auto attributeArray = Vertex::getAttributeDescriptions();
        std::vector<VkVertexInputAttributeDescription> attrDescs(
            attributeArray.begin(),
            attributeArray.end()
        );

        std::vector<VkVertexInputAttributeDescription> depthAttrs = {
			attributeArray[0]   // <— only the entry whose .location == 0
        };

        std::vector<VkVertexInputBindingDescription>    bindVec = { bindingDesc };
        std::vector<VkVertexInputAttributeDescription>  attrVec = attrDescs;
        std::cout << "About to create DepthPrepass pipeline (index 0)\n";
        m_DepthPrepassPipeline = createGeneralPipeline(
            "shaders/depthPrepass.vert.spv",    
            "shaders/depthPrepass.frag.spv",    
            m_PipelineLayout,
            m_RenderPass,
            0,               // subpass index = 0
            false,          
            /*enableDepthTest=*/  true,
            /*enableDepthWrite=*/ true,
            noColorAtt,      
            bindVec,        
            depthAttrs          
        );
        std::cout << "Done DepthPrepass pipeline\n";

        //
        // 2) G-BUFFER PASS (Subpass 1)
        //
        VkPipelineColorBlendAttachmentState gbufBlend{};
        gbufBlend.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT
            | VK_COLOR_COMPONENT_G_BIT
            | VK_COLOR_COMPONENT_B_BIT
            | VK_COLOR_COMPONENT_A_BIT;
        gbufBlend.blendEnable = VK_FALSE;
        std::vector<VkPipelineColorBlendAttachmentState> gbufferBlends(4, gbufBlend);

        std::cout << "About to create GBuffer pipeline (index 1)\n";
        m_GbufferPipeline = createGeneralPipeline(
            "shaders/shader.vert.spv",    // your normal G-Buffer vertex shader
            "shaders/shader.frag.spv",    // writes worldPos/normals/albedo → normal attachment 1
            m_PipelineLayout,
            m_RenderPass,
            1,                  
            false,              
            /*enableDepthTest=*/  true,
            /*enableDepthWrite=*/ false, 
            gbufferBlends,
            bindVec,           
            attrVec             
        );
        std::cout << "Done GBuffer pipeline\n";

        //
        // 3) LIGHTING PASS (Subpass 2)
        //
        
        VkPipelineColorBlendAttachmentState lightBlend{};
        lightBlend.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT |
            VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT |
            VK_COLOR_COMPONENT_A_BIT;
        lightBlend.blendEnable = VK_FALSE;
        std::vector<VkPipelineColorBlendAttachmentState> lightingBlends(1, lightBlend);

        std::vector<VkVertexInputBindingDescription> emptyBindings;
        std::vector<VkVertexInputAttributeDescription> emptyAttributes;

        std::cout << "About to create Lighting pipeline (index 2)\n";
        m_LightingPipeline = createGeneralPipeline(
            "shaders/lighting.vert.spv",     // NEW lighting vertex shader
            "shaders/lighting.frag.spv",     // existing lighting fragment shader
            m_PipelineLayout,
            m_RenderPass,
            2,
            false,
            false,
            false,
            lightingBlends,
            emptyBindings,
            emptyAttributes,
            false
        );
        std::cout << "Done Lighting pipeline\n";

        //
        // 4) BLITTING PASS (Subpass 3)
        //
        std::cout << "About to create Blitting pipeline (index 3)\n";
        m_BlittingPipeline = createGeneralPipeline(
            "shaders/fullscreen.vert.spv",   // reuse fullscreen quad shader
            "shaders/blit.frag.spv",         // NEW fragment shader for post-processing or blit
            m_PipelineLayout,
            m_RenderPass,
            3,
            false,
            false,
            false,
            lightingBlends,                  // same blend state as lighting
            emptyBindings,
            emptyAttributes,
            false
        );
        std::cout << "Done Blitting pipeline\n";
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
        m_Device.createImage(m_SwapChain.getSwapChainExtent().width, m_SwapChain.getSwapChainExtent().height, depthFormat, VK_IMAGE_TILING_OPTIMAL, VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT | VK_IMAGE_USAGE_INPUT_ATTACHMENT_BIT
            , VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, m_DepthImage, m_DepthImageMemory);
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


        VkDeviceSize invBufferSize = sizeof(InverseUBO);
        // Replace InverseUBO with whatever struct you pass to lighting.frag.

        m_InverseUniformBuffers.resize(MAX_FRAMES_IN_FLIGHT);
        m_InverseUniformBuffersMemory.resize(MAX_FRAMES_IN_FLIGHT);
        m_InverseUniformBuffersMapped.resize(MAX_FRAMES_IN_FLIGHT);

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            // 1) Create a host‐visible uniform buffer for the inverse matrix
            createBuffer(
                invBufferSize,
                VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                m_InverseUniformBuffers[i],
                m_InverseUniformBuffersMemory[i]
            );

            // 2) Map it so we can write to it each frame
            vkMapMemory(
                m_Device.logical(),
                m_InverseUniformBuffersMemory[i],
                0,
                invBufferSize,
                0,
                &m_InverseUniformBuffersMapped[i]
            );
        }

        VkDeviceSize lightCountSize = sizeof(int);
        // Under std140 this will be padded to 16 bytes, but we still request sizeof(int).
        m_LightCountUBOs.resize(MAX_FRAMES_IN_FLIGHT);
        m_LightCountUBOMem.resize(MAX_FRAMES_IN_FLIGHT);
        m_LightCountUBOMap.resize(MAX_FRAMES_IN_FLIGHT);

        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            // 1) Create a host‐visible uniform buffer of size sizeof(int)
            createBuffer(
                lightCountSize,
                VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                m_LightCountUBOs[i],
                m_LightCountUBOMem[i]
            );
            // 2) Map it so we can write the int (uNumLights) each frame:
            vkMapMemory(
                m_Device.logical(),
                m_LightCountUBOMem[i],
                0,
                lightCountSize,
                0,
                &m_LightCountUBOMap[i]
            );
        }

        const size_t MAX_LIGHTS = 64;
        VkDeviceSize lightStructSize = sizeof(int)           // type
            + sizeof(glm::vec3) * 2  // color + direction
            + sizeof(float)          // illuminance
            + sizeof(float)          // _pad0
            + sizeof(glm::vec3)      // position
            + sizeof(float) * 3      // intensity, range, _pad1
            ;

        VkDeviceSize ssboSize = MAX_LIGHTS * lightStructSize;

        createBuffer(
            ssboSize,
            VK_BUFFER_USAGE_STORAGE_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
            VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
            m_LightSSBO,
            m_LightSSBOMemory
        );
    }

    void Renderer::createDescriptorPool()
    {

        std::array<VkDescriptorPoolSize, 8> poolSizes{};

        // 1) camera UBO (binding 0)
        poolSizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        poolSizes[0].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        // 2) inverse UBO (binding 1)
        poolSizes[1].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        poolSizes[1].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        // 3) G-Buffer normal input attachment (binding 3)
        poolSizes[2].type = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        poolSizes[2].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        // 4) Depth input attachment (binding 4)
        poolSizes[3].type = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        poolSizes[3].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        // 5) Material textures (set 1)—a combined image sampler for each material slot.
        poolSizes[4].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        poolSizes[4].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT) * 4;


        poolSizes[5].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        poolSizes[5].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        poolSizes[6].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        poolSizes[6].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        poolSizes[7].type = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        poolSizes[7].descriptorCount = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT);

        VkDescriptorPoolCreateInfo poolInfo{};
        poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
        poolInfo.poolSizeCount = static_cast<uint32_t>(poolSizes.size());
        poolInfo.pPoolSizes = poolSizes.data();



        poolInfo.maxSets = static_cast<uint32_t>(MAX_FRAMES_IN_FLIGHT) * 2;

        if (vkCreateDescriptorPool(
            m_Device.logical(),
            &poolInfo,
            nullptr,
            &m_DescriptorPool) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create descriptor pool!");
        }
    }


    void Renderer::createDescriptorSets() {
        // 1) Allocate m_DescriptorSets_UBO using m_DescriptorSetLayout_UBO…
        std::vector<VkDescriptorSetLayout> uboLayouts(
            MAX_FRAMES_IN_FLIGHT,
            m_DescriptorSetLayout_UBO
        );
        VkDescriptorSetAllocateInfo allocInfo{ VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO };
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

        // 2) For each frame, write exactly 7 descriptors into set 0:
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; i++) {
            //
            // 2a) Camera UBO → binding 0
            //
            VkDescriptorBufferInfo cameraBufInfo{};
            cameraBufInfo.buffer = m_UniformBuffers[i];
            cameraBufInfo.offset = 0;
            cameraBufInfo.range = sizeof(UniformBufferObject);

            VkWriteDescriptorSet cameraWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            cameraWrite.dstSet = m_DescriptorSets_UBO[i];
            cameraWrite.dstBinding = 0;  // binding 0
            cameraWrite.dstArrayElement = 0;
            cameraWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            cameraWrite.descriptorCount = 1;
            cameraWrite.pBufferInfo = &cameraBufInfo;

            vkUpdateDescriptorSets(
                m_Device.logical(),
                1, &cameraWrite,
                0, nullptr
            );

            //
            // 2b) Inverse UBO → binding 1
            //
            VkDescriptorBufferInfo invBufInfo{};
            invBufInfo.buffer = m_InverseUniformBuffers[i];
            invBufInfo.offset = 0;
            invBufInfo.range = sizeof(InverseUBO);

            VkWriteDescriptorSet invWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            invWrite.dstSet = m_DescriptorSets_UBO[i];
            invWrite.dstBinding = 1;  // binding 1
            invWrite.dstArrayElement = 0;
            invWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            invWrite.descriptorCount = 1;
            invWrite.pBufferInfo = &invBufInfo;

            vkUpdateDescriptorSets(
                m_Device.logical(),
                1, &invWrite,
                0, nullptr
            );

            //
            // 2c) G-buffer albedo → binding 2
            //
            VkDescriptorImageInfo albedoInfo{};
            albedoInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            albedoInfo.imageView = m_SwapChain.getGBufferAlbedoImageViews()[i];
            albedoInfo.sampler = VK_NULL_HANDLE;  // must be null for input attachment

            VkWriteDescriptorSet albedoWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            albedoWrite.dstSet = m_DescriptorSets_UBO[i];
            albedoWrite.dstBinding = 2;  // binding 2
            albedoWrite.dstArrayElement = 0;
            albedoWrite.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
            albedoWrite.descriptorCount = 1;
            albedoWrite.pImageInfo = &albedoInfo;

            //
            // 2d) G-buffer normal → binding 3
            //
            VkDescriptorImageInfo normalInfo{};
            normalInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            normalInfo.imageView = m_SwapChain.getGBufferNormalImageViews()[i];
            normalInfo.sampler = VK_NULL_HANDLE;

            VkWriteDescriptorSet normalWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            normalWrite.dstSet = m_DescriptorSets_UBO[i];
            normalWrite.dstBinding = 3;  // binding 3
            normalWrite.dstArrayElement = 0;
            normalWrite.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
            normalWrite.descriptorCount = 1;
            normalWrite.pImageInfo = &normalInfo;

            //
            // 2e) G-buffer metallic → binding 4
            //
            VkDescriptorImageInfo metallicInfo{};
            metallicInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            metallicInfo.imageView = m_SwapChain.getGBufferMetallicImageViews()[i];
            metallicInfo.sampler = VK_NULL_HANDLE;

            VkWriteDescriptorSet metallicWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            metallicWrite.dstSet = m_DescriptorSets_UBO[i];
            metallicWrite.dstBinding = 4;  // binding 4
            metallicWrite.dstArrayElement = 0;
            metallicWrite.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
            metallicWrite.descriptorCount = 1;
            metallicWrite.pImageInfo = &metallicInfo;

            //
            // 2f) G-buffer roughness → binding 5
            //
            VkDescriptorImageInfo roughnessInfo{};
            roughnessInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            roughnessInfo.imageView = m_SwapChain.getGBufferRoughnessImageViews()[i];
            roughnessInfo.sampler = VK_NULL_HANDLE;

            VkWriteDescriptorSet roughnessWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            roughnessWrite.dstSet = m_DescriptorSets_UBO[i];
            roughnessWrite.dstBinding = 5;  // binding 5
            roughnessWrite.dstArrayElement = 0;
            roughnessWrite.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
            roughnessWrite.descriptorCount = 1;
            roughnessWrite.pImageInfo = &roughnessInfo;

            //
            // 2g) Depth → binding 6
            //
            VkDescriptorImageInfo depthInfo{};
            depthInfo.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
            depthInfo.imageView = m_DepthImageView;  // your single depth‐image view
            depthInfo.sampler = VK_NULL_HANDLE;

            VkWriteDescriptorSet depthWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            depthWrite.dstSet = m_DescriptorSets_UBO[i];
            depthWrite.dstBinding = 6;  // binding 6
            depthWrite.dstArrayElement = 0;
            depthWrite.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
            depthWrite.descriptorCount = 1;
            depthWrite.pImageInfo = &depthInfo;

            VkDescriptorBufferInfo lightCountInfo{};
            lightCountInfo.buffer = m_LightCountUBOs[i];
            lightCountInfo.offset = 0;
            lightCountInfo.range = sizeof(int);  

            VkWriteDescriptorSet lightCountWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            lightCountWrite.dstSet = m_DescriptorSets_UBO[i]; // still set 0
            lightCountWrite.dstBinding = 7;
            lightCountWrite.dstArrayElement = 0;
            lightCountWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            lightCountWrite.descriptorCount = 1;
            lightCountWrite.pBufferInfo = &lightCountInfo;

            //
            // 2i) LightBuffer SSBO → binding 8 (set 0)
            //
            VkDescriptorBufferInfo lightSSBOInfo{};
            lightSSBOInfo.buffer = m_LightSSBO;
            lightSSBOInfo.offset = 0;
            lightSSBOInfo.range = VK_WHOLE_SIZE; // entire SSBO

            VkWriteDescriptorSet lightSSBOWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            lightSSBOWrite.dstSet = m_DescriptorSets_UBO[i]; // still set 0
            lightSSBOWrite.dstBinding = 8;
            lightSSBOWrite.dstArrayElement = 0;
            lightSSBOWrite.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            lightSSBOWrite.descriptorCount = 1;
            lightSSBOWrite.pBufferInfo = &lightSSBOInfo;


            VkDescriptorImageInfo hdrInfo{};
            hdrInfo.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
            hdrInfo.imageView = m_SwapChain.getHDRImageViews()[i]; // Replace with your actual HDR getter
            hdrInfo.sampler = VK_NULL_HANDLE;

            VkWriteDescriptorSet hdrWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            hdrWrite.dstSet = m_DescriptorSets_UBO[i];
            hdrWrite.dstBinding = 9;  // binding 6 for HDR
            hdrWrite.dstArrayElement = 0;
            hdrWrite.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
            hdrWrite.descriptorCount = 1;
            hdrWrite.pImageInfo = &hdrInfo;


            // Now do one more vkUpdateDescriptorSets on these two writes:
            std::array<VkWriteDescriptorSet, 2> lightWrites = {
                lightCountWrite,
                lightSSBOWrite
            };

            // Finally, update all 4 G-buffer input attachments at once:
            std::array<VkWriteDescriptorSet, 4> gbufWrites = {
                albedoWrite,
                normalWrite,
                metallicWrite,
                roughnessWrite
            };

  

            vkUpdateDescriptorSets(
                m_Device.logical(),
                static_cast<uint32_t>(gbufWrites.size()),
                gbufWrites.data(),
                0,
                nullptr
            );

            // Update depth separately:
            vkUpdateDescriptorSets(
                m_Device.logical(),
                1, &depthWrite,
                0, nullptr
            );

            vkUpdateDescriptorSets(
                m_Device.logical(),
                static_cast<uint32_t>(lightWrites.size()),
                lightWrites.data(),
                0,
                nullptr
            );

            vkUpdateDescriptorSets(
                m_Device.logical(),
                1,
                &hdrWrite,
                0,
                nullptr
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

        VkSampler gbufferSampler = m_SwapChain.getGBufferSampler();

        // One loop per in-flight frame:
        for (size_t i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i) {

            VkDescriptorBufferInfo lightCountInfo{};
            lightCountInfo.buffer = m_LightCountUBOs[i];      // one per frame
            lightCountInfo.offset = 0;
            lightCountInfo.range = sizeof(int);                // std140 will interpret as 16 bytes

            VkWriteDescriptorSet lightCountWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            lightCountWrite.dstSet = m_DescriptorSets_UBO[i];
            lightCountWrite.dstBinding = 7;                    
            lightCountWrite.dstArrayElement = 0;
            lightCountWrite.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
            lightCountWrite.descriptorCount = 1;
            lightCountWrite.pBufferInfo = &lightCountInfo;

            VkDescriptorBufferInfo lightSSBOInfo{};
            lightSSBOInfo.buffer = m_LightSSBO;
            lightSSBOInfo.offset = 0;
            lightSSBOInfo.range = VK_WHOLE_SIZE;

            VkWriteDescriptorSet lightSSBOWrite{ VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET };
            lightSSBOWrite.dstSet = m_DescriptorSets_UBO[i];
            lightSSBOWrite.dstBinding = 8;                     
            lightSSBOWrite.dstArrayElement = 0;
            lightSSBOWrite.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
            lightSSBOWrite.descriptorCount = 1;
            lightSSBOWrite.pBufferInfo = &lightSSBOInfo;

            // (3) Pack them into an array and update in one call:
            std::array<VkWriteDescriptorSet, 2> descriptorWrites = {
            	lightCountWrite,
				lightSSBOWrite
            };

            vkUpdateDescriptorSets(
                m_Device.logical(),
                static_cast<uint32_t>(descriptorWrites.size()),
                descriptorWrites.data(),
                0,
                nullptr
            );
        }
    }

    void Renderer::updateLights(uint32_t currentImage) {
        // 1) Update the UBO “uNumLights”:

        int num = static_cast<int>(m_SceneLights.size());
        memcpy(m_LightCountUBOMap[currentImage], &num, sizeof(int));

        void* ssboData = nullptr;
        vkMapMemory(m_Device.logical(), m_LightSSBOMemory, 0, VK_WHOLE_SIZE, 0, &ssboData);
        // Copy exactly num elements (ensure num ≤ MAX_LIGHTS):
        memcpy(ssboData, m_SceneLights.data(), sizeof(Light) * num);
        vkUnmapMemory(m_Device.logical(), m_LightSSBOMemory);
    }

    void Renderer::addLight(Light light)
    {
        m_SceneLights.push_back(light);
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
        // 1) Begin the command buffer
        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = 0;
        beginInfo.pInheritanceInfo = nullptr;

        if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
            throw std::runtime_error("failed to begin recording command buffer!");
        }

        // 2) Begin the render pass (with 3 attachments: swapchain, G-buffer, depth)
        VkRenderPassBeginInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
        renderPassInfo.renderPass = m_RenderPass;
        renderPassInfo.framebuffer = m_SwapChain.getFramebuffers()[imageIndex];
        renderPassInfo.renderArea.offset = { 0, 0 };
        renderPassInfo.renderArea.extent = m_SwapChain.getSwapChainExtent();



        // We have 3 clear values (swapchain normal, G-buffer normal, depth)
        std::array<VkClearValue, 7> clearValues{};
        clearValues[0].color = { { 0.0f, 0.0f, 0.0f, 1.0f } }; // swapchain
        clearValues[1].color = { { 0.0f, 0.0f, 0.0f, 1.0f } }; // G-buffer
        clearValues[2].color = { { 0.0f, 0.0f, 0.0f, 1.0f } }; // G-buffer
        clearValues[3].color = { { 0.0f, 0.0f, 0.0f, 1.0f } }; // G-buffer
        clearValues[4].color = { { 0.0f, 0.0f, 0.0f, 1.0f } }; // G-buffer
        clearValues[5].depthStencil = { 1.0f, 0 };   // depth
        clearValues[6].color = { { 0.0f, 0.0f, 0.0f, 1.0f } }; // G-buffer
        renderPassInfo.clearValueCount = static_cast<uint32_t>(clearValues.size());
        renderPassInfo.pClearValues = clearValues.data();

        vkCmdBeginRenderPass(
            commandBuffer,
            &renderPassInfo,
            VK_SUBPASS_CONTENTS_INLINE
        );


        //
        // SUBPASS 0: DEPTH‐ONLY PREPASS
        //
        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_DepthPrepassPipeline
        );

        // For each mesh, call Model::draw(..., false)
        for (auto const& mesh : models) {
            mesh->draw(
                commandBuffer,
                m_PipelineLayout,
                &m_SwapChain,
                m_DescriptorSets_UBO.data(),
                m_CurrentFrame,
                /*populateGBuffer=*/ false
            );
        }

        //
        // Advance to subpass 1
        //
        vkCmdNextSubpass(commandBuffer, VK_SUBPASS_CONTENTS_INLINE);

        //
        //SUBPASS 1: G-BUFFER GEOMETRY
        //
        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_GbufferPipeline
        );


        for (auto const& mesh : models) {
            mesh->draw(
                commandBuffer,
                m_PipelineLayout,
                &m_SwapChain,
                m_DescriptorSets_UBO.data(),
                m_CurrentFrame,
                /*populateGBuffer=*/ true
            );
        }

        //
        //Advance to subpass 2
        //
        vkCmdNextSubpass(commandBuffer, VK_SUBPASS_CONTENTS_INLINE);

        //
        //SUBPASS 2: LIGHTING PASS
        //
        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_LightingPipeline
        );

        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_PipelineLayout,
            /*firstSet=*/ 0,
            /*descriptorSetCount=*/ 1,
            &m_DescriptorSets_UBO[imageIndex],
            /*dynamicOffsetCount=*/ 0,
            nullptr
        );

        vkCmdDraw(commandBuffer, 3, 1, 0, 0);

        vkCmdNextSubpass(commandBuffer, VK_SUBPASS_CONTENTS_INLINE);

        vkCmdBindPipeline(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_BlittingPipeline
        );

        vkCmdBindDescriptorSets(
            commandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            m_PipelineLayout,
            /*firstSet=*/ 0,
            /*descriptorSetCount=*/ 1,
            &m_DescriptorSets_UBO[imageIndex],
            /*dynamicOffsetCount=*/ 0,
            nullptr
        );


        vkCmdDraw(commandBuffer, 3, 1, 0, 0);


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


        InverseUBO invUbo{};
        invUbo.invProj = glm::inverse(ubo.proj);
        invUbo.invView = glm::inverse(ubo.view);

        // Copy into the mapped inverse‐UBO buffer:
        memcpy(m_InverseUniformBuffersMapped[currentImage], &invUbo, sizeof(invUbo));
    }


    void QVR::Renderer::createRenderPass()
    {
        //
        // 1) Describe Attachment 0 = Swapchain Color (final lighting output)
        //
        VkAttachmentDescription swapchainColorAttachment{};
        swapchainColorAttachment.format = m_SwapChain.getSwapChainImageFormat();
        swapchainColorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        swapchainColorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        swapchainColorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        swapchainColorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        swapchainColorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        // For the final swapchain image we’ll transition to PRESENT
        swapchainColorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        swapchainColorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

        //
        // 2) Describe Attachment 1 = G‐Buffer (single offscreen normal image)
        //
        VkAttachmentDescription gbufferAttachment{};
        gbufferAttachment.format = m_SwapChain.getSwapChainImageFormat();     
        gbufferAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        gbufferAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        gbufferAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        gbufferAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        gbufferAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        // After lighting we’ll transition it to SHADER_READ_ONLY if you sample elsewhere, or DONT_CARE
        gbufferAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        gbufferAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkAttachmentDescription gnormalsAttachment{};
        gnormalsAttachment.format = VK_FORMAT_R8G8B8A8_UNORM;
        gnormalsAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        gnormalsAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        gnormalsAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        gnormalsAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        gnormalsAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        // After lighting we’ll transition it to SHADER_READ_ONLY if you sample elsewhere, or DONT_CARE
        gnormalsAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        gnormalsAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkAttachmentDescription gmetalnessAttachment{};
        gmetalnessAttachment.format = VK_FORMAT_B8G8R8A8_SRGB;
        gmetalnessAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        gmetalnessAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        gmetalnessAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        gmetalnessAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        gmetalnessAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkAttachmentDescription grougnessAttachment{};
        grougnessAttachment.format = VK_FORMAT_B8G8R8A8_SRGB;
        grougnessAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        grougnessAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        grougnessAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        grougnessAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        grougnessAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        //
        // 3) Describe Attachment 2 = Depth
        //
        // 2: Depth
        VkAttachmentDescription depthAttachment{};
        depthAttachment.format = findDepthFormat();  
        depthAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        // For Subpass 0: we CLEAR depth; for Subpass 1: we LOAD depth
        depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        // We won’t need depth after Subpass 2, so we can store or not:
        depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        depthAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
        depthAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        // We start UNDEFINED, Subpass 0 (DEPTH_STENCIL_ATTACHMENT_OPTIMAL) need it in the last subpass
        depthAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

        depthAttachment.finalLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;

        VkAttachmentDescription hdrAttachment{};
        hdrAttachment.format = VK_FORMAT_R16G16B16A16_SFLOAT;
        hdrAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
        hdrAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        hdrAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        hdrAttachment.finalLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        //
        // 4) Put all three attachments into one array, in this exact order:
        //    [0] = swapchain normal, [1] = G‐Buffer, [2] = depth
        //
        std::array<VkAttachmentDescription, 7> attachments = {
        	swapchainColorAttachment,   // index 0: final output
			gbufferAttachment,           // index 1: store diffuse (RGBA8)
        	gnormalsAttachment,           // index 2: store normals (RGBA16 or RGBA8)
            gmetalnessAttachment,         // index 3: store metalness (R8)
            grougnessAttachment,        // index 4: store roughness (R8)
			depthAttachment,             // index 5: depth (D32)
            hdrAttachment
        };

        ////////////////
        //ATACHMENT REFS
        ////////////////

       // Subpass 0: depth only
        VkAttachmentReference depthOnlyRef{};
        depthOnlyRef.attachment = 5;   // index of depthAttachment
        depthOnlyRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        // Subpass 1: G-buffer
        VkAttachmentReference albedoRef{ 1, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
        VkAttachmentReference normalRef{ 2,VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
        VkAttachmentReference metalRef{ 3, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
        VkAttachmentReference roughRef{ 4, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL };
        std::array<VkAttachmentReference, 4> colorRefs = { albedoRef, normalRef, metalRef, roughRef };

        // SubPass 1
        VkAttachmentReference depthReadRef{};
        depthReadRef.attachment = 5;   // same depthAttachment
        depthReadRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        // Subpass 2: lighting
        VkAttachmentReference swapchainColorRef{};
        swapchainColorRef.attachment = 0; // index of swapchainColorAttachment
        swapchainColorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        // We also need an input reference for the G-buffer in Subpass 2:
        VkAttachmentReference albedoInputRef{ 1,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkAttachmentReference normalInputRef{ 2,VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkAttachmentReference metalInputRef{ 3, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        VkAttachmentReference roughInputRef{ 4, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL };
        std::array<VkAttachmentReference, 4> gBufferInputRefs = {
            albedoInputRef,
            normalInputRef,
            metalInputRef,
            roughInputRef
        };

        // Add this for depth‐as‐input (attachment index 2):
        VkAttachmentReference depthInputRef{};
        depthInputRef.attachment = 5;                      // depth is attachment index 2
        depthInputRef.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;

        VkAttachmentReference hdrInputRef{};
        hdrInputRef.attachment = 6;
        hdrInputRef.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

        VkAttachmentReference hdrColorRef{};
        hdrColorRef.attachment = 6; // index of swapchainColorAttachment
        hdrColorRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        ////////////////
        //Subpasses 
        ////////////////

        // DESCRIPTIONS
        std::array<VkSubpassDescription, 4> subpasses{};

        // Subpass 0: Depth‐only pre-pass
        subpasses[0].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        subpasses[0].colorAttachmentCount = 0;                      // no normal
        subpasses[0].pColorAttachments = nullptr;
        subpasses[0].pDepthStencilAttachment = &depthOnlyRef;
        subpasses[0].pInputAttachments = nullptr;
        subpasses[0].pResolveAttachments = nullptr;
        subpasses[0].preserveAttachmentCount = 0;
        subpasses[0].pPreserveAttachments = nullptr;

        // Subpass 1: G-Buffer pass
        subpasses[1].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
        // one normal output: G-buffer
        subpasses[1].colorAttachmentCount = colorRefs.size();
        subpasses[1].pColorAttachments = colorRefs.data();
        // same depth attachment, but depth write will be disabled inside the pipeline
        subpasses[1].pDepthStencilAttachment = &depthReadRef;
        subpasses[1].pInputAttachments = nullptr;
        subpasses[1].pResolveAttachments = nullptr;
        subpasses[1].preserveAttachmentCount = 0;
        subpasses[1].pPreserveAttachments = nullptr;

        // Subpass 2: Lighting pass
        subpasses[2].pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;

        // Bind normal output 
        subpasses[2].colorAttachmentCount = 1;
        subpasses[2].pColorAttachments = &hdrColorRef;

        // No depth‐write here
        subpasses[2].pDepthStencilAttachment = nullptr;

        //Subpass 3 
        subpasses[3].colorAttachmentCount = 1;
        subpasses[3].pColorAttachments = &swapchainColorRef;
        subpasses[3].pDepthStencilAttachment = nullptr;
        subpasses[3].inputAttachmentCount = 1;
        subpasses[3].pInputAttachments = &hdrInputRef;

        // No depth‐write here
        subpasses[3].pDepthStencilAttachment = nullptr;

        std::array<VkAttachmentReference, 5> subpass2Inputs = {
           
            gBufferInputRefs[0],
            gBufferInputRefs[1],
            gBufferInputRefs[2],
            gBufferInputRefs[3],
        	depthInputRef,
        };
        subpasses[2].inputAttachmentCount = subpass2Inputs.size();
        subpasses[2].pInputAttachments = subpass2Inputs.data();

        subpasses[2].pResolveAttachments = nullptr;
        subpasses[2].preserveAttachmentCount = 0;
        subpasses[2].pPreserveAttachments = nullptr;


        //SUBPASS DEPENDENCIES
        std::array<VkSubpassDependency, 4> dependencies{};

        // Subpass 0 to Subpass 1:  
        dependencies[0].srcSubpass = 0;
        dependencies[0].dstSubpass = 1;
        dependencies[0].srcStageMask = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;    // finished writing depth
        dependencies[0].dstStageMask = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT;   // begin depth test in Subpass 1
        dependencies[0].srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        dependencies[0].dstAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
        dependencies[0].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

        // Subpass 1 to Subpass 2:
        dependencies[1].srcSubpass = 1;
        dependencies[1].dstSubpass = 2;
        dependencies[1].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependencies[1].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        dependencies[1].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        dependencies[1].dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        dependencies[1].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

        dependencies[2].srcSubpass = 1;  // depth was written in subpass 1
        dependencies[2].dstSubpass = 2;  // now we read it in subpass 2
        dependencies[2].srcStageMask = VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        dependencies[2].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        dependencies[2].srcAccessMask = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
        dependencies[2].dstAccessMask = VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
        dependencies[2].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;

        // Subpass 2 to Subpass 3
        dependencies[3].srcSubpass = 2;
        dependencies[3].dstSubpass = 3;
        dependencies[3].srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
        dependencies[3].dstStageMask = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        dependencies[3].srcAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;
        dependencies[3].dstAccessMask = VK_ACCESS_INPUT_ATTACHMENT_READ_BIT;
        dependencies[3].dependencyFlags = VK_DEPENDENCY_BY_REGION_BIT;



        //
        // Create the RenderPass
        //
        VkRenderPassCreateInfo renderPassInfo{};
        renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
        renderPassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
        renderPassInfo.pAttachments = attachments.data();
        renderPassInfo.subpassCount = static_cast<uint32_t>(subpasses.size());
        renderPassInfo.pSubpasses = subpasses.data();
        renderPassInfo.dependencyCount = static_cast<uint32_t>(dependencies.size());
        renderPassInfo.pDependencies = dependencies.data();

        if (vkCreateRenderPass(m_Device.logical(), &renderPassInfo, nullptr, &m_RenderPass) != VK_SUCCESS) {
            throw std::runtime_error("failed to create render pass!");
        }
    }


    void Renderer::createDescriptorSetLayout()
    {

        std::vector<VkDescriptorSetLayoutBinding> set0Bindings;

        // Binding 0: camera UBO
        VkDescriptorSetLayoutBinding cameraBinding{};
        cameraBinding.binding = 0;
        cameraBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        cameraBinding.descriptorCount = 1;
        cameraBinding.stageFlags = VK_SHADER_STAGE_VERTEX_BIT;
        cameraBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(cameraBinding);

        // Binding 1: inverse UBO (used in lighting.frag)
        VkDescriptorSetLayoutBinding invBinding{};
        invBinding.binding = 1;
        invBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        invBinding.descriptorCount = 1;
        invBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        invBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(invBinding);

        // Binding 2: albedo (input attachment)
        VkDescriptorSetLayoutBinding albedoInputBinding{};
        albedoInputBinding.binding = 2;
        albedoInputBinding.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        albedoInputBinding.descriptorCount = 1;
        albedoInputBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        albedoInputBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(albedoInputBinding);

        // Binding 3: normal (input attachment)
        VkDescriptorSetLayoutBinding normalInputBinding{};
        normalInputBinding.binding = 3;
        normalInputBinding.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        normalInputBinding.descriptorCount = 1;
        normalInputBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        normalInputBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(normalInputBinding);

        // Binding 4: metallic (input attachment)
        VkDescriptorSetLayoutBinding metallicInputBinding{};
        metallicInputBinding.binding = 4;
        metallicInputBinding.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        metallicInputBinding.descriptorCount = 1;
        metallicInputBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        metallicInputBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(metallicInputBinding);

        // Binding 5: roughness (input attachment)
        VkDescriptorSetLayoutBinding roughnessInputBinding{};
        roughnessInputBinding.binding = 5;
        roughnessInputBinding.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        roughnessInputBinding.descriptorCount = 1;
        roughnessInputBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        roughnessInputBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(roughnessInputBinding);

        // Binding 6: depth (input attachment)
        VkDescriptorSetLayoutBinding depthInputBinding{};
        depthInputBinding.binding = 6;
        depthInputBinding.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT;
        depthInputBinding.descriptorCount = 1;
        depthInputBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        depthInputBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(depthInputBinding);

        VkDescriptorSetLayoutBinding lightCountBinding{};
        lightCountBinding.binding = 7;                                // must match GLSL 'binding = 7'
        lightCountBinding.descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; // it's a UBO
        lightCountBinding.descriptorCount = 1;                                // one int (std140 will pad it)
        lightCountBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;     // only in fragment shader
        lightCountBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(lightCountBinding);

        // LightBuffer SSBO at binding 8
        VkDescriptorSetLayoutBinding lightSSBOBinding{};
        lightSSBOBinding.binding = 8;                                // must match GLSL 'binding = 8'
        lightSSBOBinding.descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; // SSBO
        lightSSBOBinding.descriptorCount = 1;                                // one array of Light
        lightSSBOBinding.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;     // only in fragment shader
        lightSSBOBinding.pImmutableSamplers = nullptr;
        set0Bindings.push_back(lightSSBOBinding);

        VkDescriptorSetLayoutBinding hdr{};
        hdr.binding = 9;                                // must match GLSL 'binding = 8'
        hdr.descriptorType = VK_DESCRIPTOR_TYPE_INPUT_ATTACHMENT; // SSBO
        hdr.descriptorCount = 1;                                // one array of Light
        hdr.stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;     // only in fragment shader
        hdr.pImmutableSamplers = nullptr;
        set0Bindings.push_back(hdr);

        // Finally create the VkDescriptorSetLayout using all 7 bindings:
        VkDescriptorSetLayoutCreateInfo set0Info{};
        set0Info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        set0Info.bindingCount = static_cast<uint32_t>(set0Bindings.size());
        set0Info.pBindings = set0Bindings.data();

        if (vkCreateDescriptorSetLayout(
            m_Device.logical(),
            &set0Info,
            nullptr,
            &m_DescriptorSetLayout_UBO   // this is “set 0”
        ) != VK_SUCCESS)
        {
            throw std::runtime_error("failed to create descriptor set layout for set 0!");
        }

        //
        //Set 1: Material textures
        //
        std::array<VkDescriptorSetLayoutBinding, 4> bindingsOne{};

        // Albedo binding 0
        bindingsOne[0].binding = 0;
        bindingsOne[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindingsOne[0].descriptorCount = 1;
        bindingsOne[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        // Normal binding 1
        bindingsOne[1].binding = 1;
        bindingsOne[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindingsOne[1].descriptorCount = 1;
        bindingsOne[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        // Metallic binding 2
        bindingsOne[2].binding = 2;
        bindingsOne[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindingsOne[2].descriptorCount = 1;
        bindingsOne[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        // Roughness binding 3
        bindingsOne[3].binding = 3;
        bindingsOne[3].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        bindingsOne[3].descriptorCount = 1;
        bindingsOne[3].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;



        VkDescriptorSetLayoutCreateInfo set1Info{};
        set1Info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        set1Info.bindingCount = static_cast<uint32_t>(bindingsOne.size());
        set1Info.pBindings = bindingsOne.data();

        if (vkCreateDescriptorSetLayout(
            m_Device.logical(),
            &set1Info,
            nullptr,
            &m_DescriptorSetLayout_Textures  // This is the “set 1” layout
        ) != VK_SUCCESS) {
            throw std::runtime_error("failed to create descriptor set layout for set 1!");
        }


        //Set 2: Lighting sampler

        std::array<VkDescriptorSetLayoutBinding, 3> lightingBindings = {};
        lightingBindings[0].binding = 0;
        lightingBindings[0].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        lightingBindings[0].descriptorCount = 1;
        lightingBindings[0].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        lightingBindings[0].pImmutableSamplers = nullptr;

        lightingBindings[1] = lightCountBinding;
        lightingBindings[2] = lightSSBOBinding;

        VkDescriptorSetLayoutCreateInfo set2Info{};
        set2Info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        set2Info.bindingCount = static_cast<uint32_t>(lightingBindings.size());
        set2Info.pBindings = lightingBindings.data();

        if (vkCreateDescriptorSetLayout(
            m_Device.logical(),
            &set2Info,
            nullptr,
            &m_LightingSetLayout  // This is the “set 2” layout
        ) != VK_SUCCESS) {
            throw std::runtime_error("failed to create descriptor set layout for set 2!");
        }

        //
        // Create the pipeline layout combining sets 0, 1, 2
        //
        std::array<VkDescriptorSetLayout, 3> setLayouts = {
            m_DescriptorSetLayout_UBO,       // set 0 (bindings 0,1,3,4)
            m_DescriptorSetLayout_Textures,  // set 1 (bindings 0,1)
            m_LightingSetLayout              // set 2 (binding 0)
        };

        // push constant for model matrix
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
        ) != VK_SUCCESS) {
            throw std::runtime_error("failed to create pipeline layout!");
        }
    }

} // namespace QVR
