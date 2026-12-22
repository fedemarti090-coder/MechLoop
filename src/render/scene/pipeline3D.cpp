#include "pipeline3D.hpp"

#include <cstring>
#include <fstream>

namespace mech::render::scene
{

    namespace
    {

        bool readBinaryFile(const std::string &path, std::vector<char> &outData)
        {
            std::ifstream file(path, std::ios::ate | std::ios::binary);
            if (!file.is_open())
            {
                return false;
            }

            const std::streamsize size = file.tellg();
            if (size <= 0 || (size % 4) != 0)
            {
                return false;
            }

            outData.resize(static_cast<std::size_t>(size));
            file.seekg(0);
            return static_cast<bool>(file.read(outData.data(), size));
        }

    } // namespace

    Pipeline3D::~Pipeline3D()
    {
        shutdown();
    }

    bool Pipeline3D::init(const Pipeline3DCreateInfo &info)
    {
        if (info.device == VK_NULL_HANDLE || info.physicalDevice == VK_NULL_HANDLE)
        {
            return false;
        }

        device_ = info.device;
        physicalDevice_ = info.physicalDevice;
        graphicsQueue_ = info.graphicsQueue;
        commandPool_ = info.commandPool;
        colorFormat_ = info.colorFormat;
        depthFormat_ = info.depthFormat;

        if (!createPipelineLayout())
        {
            shutdown();
            return false;
        }

        if (!createGraphicsPipeline(info.vertSpvPath, info.fragSpvPath, false))
        {
            shutdown();
            return false;
        }

        if (!createLinePipeline(info.vertSpvPath, info.fragSpvPath))
        {
            shutdown();
            return false;
        }

        if (info.supportsFillModeNonSolid)
        {
            hasWireframe_ = createGraphicsPipeline(info.vertSpvPath, info.fragSpvPath, true);
        }

        return true;
    }

    void Pipeline3D::shutdown()
    {
        if (device_ == VK_NULL_HANDLE)
        {
            return;
        }

        destroyMeshes();

        if (linePipeline_ != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(device_, linePipeline_, nullptr);
            linePipeline_ = VK_NULL_HANDLE;
        }
        if (wireframePipeline_ != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(device_, wireframePipeline_, nullptr);
            wireframePipeline_ = VK_NULL_HANDLE;
        }
        if (solidPipeline_ != VK_NULL_HANDLE)
        {
            vkDestroyPipeline(device_, solidPipeline_, nullptr);
            solidPipeline_ = VK_NULL_HANDLE;
        }
        if (pipelineLayout_ != VK_NULL_HANDLE)
        {
            vkDestroyPipelineLayout(device_, pipelineLayout_, nullptr);
            pipelineLayout_ = VK_NULL_HANDLE;
        }

        device_ = VK_NULL_HANDLE;
        physicalDevice_ = VK_NULL_HANDLE;
        graphicsQueue_ = VK_NULL_HANDLE;
        commandPool_ = VK_NULL_HANDLE;
        hasWireframe_ = false;
    }

    bool Pipeline3D::createPipelineLayout()
    {
        VkPushConstantRange pushRange{};
        pushRange.stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        pushRange.offset = 0;
        pushRange.size = sizeof(PushConstants3D);

        VkPipelineLayoutCreateInfo layoutInfo{};
        layoutInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
        layoutInfo.pushConstantRangeCount = 1;
        layoutInfo.pPushConstantRanges = &pushRange;

        return vkCreatePipelineLayout(device_, &layoutInfo, nullptr, &pipelineLayout_) == VK_SUCCESS;
    }

    VkShaderModule Pipeline3D::createShaderModule(const std::vector<char> &spirv) const
    {
        VkShaderModuleCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
        createInfo.codeSize = spirv.size();
        createInfo.pCode = reinterpret_cast<const std::uint32_t *>(spirv.data());

        VkShaderModule module = VK_NULL_HANDLE;
        if (vkCreateShaderModule(device_, &createInfo, nullptr, &module) != VK_SUCCESS)
        {
            return VK_NULL_HANDLE;
        }
        return module;
    }

    bool Pipeline3D::createGraphicsPipeline(
        const std::string &vertSpvPath,
        const std::string &fragSpvPath,
        bool wireframe)
    {
        std::vector<char> vertCode;
        std::vector<char> fragCode;
        if (!readBinaryFile(vertSpvPath, vertCode) || !readBinaryFile(fragSpvPath, fragCode))
        {
            return false;
        }

        VkShaderModule vertModule = createShaderModule(vertCode);
        VkShaderModule fragModule = createShaderModule(fragCode);
        if (vertModule == VK_NULL_HANDLE || fragModule == VK_NULL_HANDLE)
        {
            if (fragModule != VK_NULL_HANDLE)
                vkDestroyShaderModule(device_, fragModule, nullptr);
            if (vertModule != VK_NULL_HANDLE)
                vkDestroyShaderModule(device_, vertModule, nullptr);
            return false;
        }

        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = vertModule;
        stages[0].pName = "main";

        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = fragModule;
        stages[1].pName = "main";

        VkVertexInputBindingDescription binding{};
        binding.binding = 0;
        binding.stride = sizeof(Vertex3D);
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attrs[3]{};
        attrs[0].location = 0;
        attrs[0].binding = 0;
        attrs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
        attrs[0].offset = offsetof(Vertex3D, position);

        attrs[1].location = 1;
        attrs[1].binding = 0;
        attrs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
        attrs[1].offset = offsetof(Vertex3D, normal);

        attrs[2].location = 2;
        attrs[2].binding = 0;
        attrs[2].format = VK_FORMAT_R32G32B32_SFLOAT;
        attrs[2].offset = offsetof(Vertex3D, color);

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount = 1;
        vertexInput.pVertexBindingDescriptions = &binding;
        vertexInput.vertexAttributeDescriptionCount = 3;
        vertexInput.pVertexAttributeDescriptions = attrs;

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.polygonMode = wireframe ? VK_POLYGON_MODE_LINE : VK_POLYGON_MODE_FILL;
        rasterizer.cullMode = wireframe ? VK_CULL_MODE_NONE : VK_CULL_MODE_BACK_BIT;
        rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterizer.lineWidth = 1.0f;

        VkPipelineMultisampleStateCreateInfo multisample{};
        multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = VK_TRUE;
        depthStencil.depthWriteEnable = VK_TRUE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

        VkPipelineColorBlendAttachmentState blendAttachment{};
        blendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;

        VkPipelineColorBlendStateCreateInfo colorBlend{};
        colorBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlend.attachmentCount = 1;
        colorBlend.pAttachments = &blendAttachment;

        VkDynamicState dynamicStates[2]{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = 2;
        dynamicState.pDynamicStates = dynamicStates;

        VkPipelineRenderingCreateInfo renderingInfo{};
        renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachmentFormats = &colorFormat_;
        renderingInfo.depthAttachmentFormat = depthFormat_;

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.pNext = &renderingInfo;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisample;
        pipelineInfo.pDepthStencilState = &depthStencil;
        pipelineInfo.pColorBlendState = &colorBlend;
        pipelineInfo.pDynamicState = &dynamicState;
        pipelineInfo.layout = pipelineLayout_;

        VkPipeline outPipeline = VK_NULL_HANDLE;
        const VkResult res = vkCreateGraphicsPipelines(
            device_, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &outPipeline);

        vkDestroyShaderModule(device_, fragModule, nullptr);
        vkDestroyShaderModule(device_, vertModule, nullptr);

        if (res != VK_SUCCESS)
        {
            return false;
        }

        if (wireframe)
        {
            wireframePipeline_ = outPipeline;
        }
        else
        {
            solidPipeline_ = outPipeline;
        }
        return true;
    }

    bool Pipeline3D::createLinePipeline(
        const std::string &vertSpvPath,
        const std::string &fragSpvPath)
    {
        std::vector<char> vertCode;
        std::vector<char> fragCode;
        if (!readBinaryFile(vertSpvPath, vertCode) || !readBinaryFile(fragSpvPath, fragCode))
        {
            return false;
        }

        VkShaderModule vertModule = createShaderModule(vertCode);
        VkShaderModule fragModule = createShaderModule(fragCode);
        if (vertModule == VK_NULL_HANDLE || fragModule == VK_NULL_HANDLE)
        {
            if (fragModule != VK_NULL_HANDLE)
                vkDestroyShaderModule(device_, fragModule, nullptr);
            if (vertModule != VK_NULL_HANDLE)
                vkDestroyShaderModule(device_, vertModule, nullptr);
            return false;
        }

        VkPipelineShaderStageCreateInfo stages[2]{};
        stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT;
        stages[0].module = vertModule;
        stages[0].pName = "main";

        stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
        stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT;
        stages[1].module = fragModule;
        stages[1].pName = "main";

        VkVertexInputBindingDescription binding{};
        binding.binding = 0;
        binding.stride = sizeof(Vertex3D);
        binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

        VkVertexInputAttributeDescription attrs[3]{};
        attrs[0].location = 0;
        attrs[0].binding = 0;
        attrs[0].format = VK_FORMAT_R32G32B32_SFLOAT;
        attrs[0].offset = offsetof(Vertex3D, position);

        attrs[1].location = 1;
        attrs[1].binding = 0;
        attrs[1].format = VK_FORMAT_R32G32B32_SFLOAT;
        attrs[1].offset = offsetof(Vertex3D, normal);

        attrs[2].location = 2;
        attrs[2].binding = 0;
        attrs[2].format = VK_FORMAT_R32G32B32_SFLOAT;
        attrs[2].offset = offsetof(Vertex3D, color);

        VkPipelineVertexInputStateCreateInfo vertexInput{};
        vertexInput.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
        vertexInput.vertexBindingDescriptionCount = 1;
        vertexInput.pVertexBindingDescriptions = &binding;
        vertexInput.vertexAttributeDescriptionCount = 3;
        vertexInput.pVertexAttributeDescriptions = attrs;

        VkPipelineInputAssemblyStateCreateInfo inputAssembly{};
        inputAssembly.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
        inputAssembly.topology = VK_PRIMITIVE_TOPOLOGY_LINE_LIST;

        VkPipelineViewportStateCreateInfo viewportState{};
        viewportState.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
        viewportState.viewportCount = 1;
        viewportState.scissorCount = 1;

        VkPipelineRasterizationStateCreateInfo rasterizer{};
        rasterizer.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
        rasterizer.polygonMode = VK_POLYGON_MODE_FILL;
        rasterizer.cullMode = VK_CULL_MODE_NONE;
        rasterizer.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
        rasterizer.lineWidth = 1.0f;

        VkPipelineMultisampleStateCreateInfo multisample{};
        multisample.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
        multisample.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

        VkPipelineDepthStencilStateCreateInfo depthStencil{};
        depthStencil.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
        depthStencil.depthTestEnable = VK_TRUE;
        depthStencil.depthWriteEnable = VK_FALSE;
        depthStencil.depthCompareOp = VK_COMPARE_OP_LESS;

        VkPipelineColorBlendAttachmentState blendAttachment{};
        blendAttachment.colorWriteMask =
            VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT |
            VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
        blendAttachment.blendEnable = VK_TRUE;
        blendAttachment.srcColorBlendFactor = VK_BLEND_FACTOR_SRC_ALPHA;
        blendAttachment.dstColorBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blendAttachment.colorBlendOp = VK_BLEND_OP_ADD;
        blendAttachment.srcAlphaBlendFactor = VK_BLEND_FACTOR_ONE;
        blendAttachment.dstAlphaBlendFactor = VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
        blendAttachment.alphaBlendOp = VK_BLEND_OP_ADD;

        VkPipelineColorBlendStateCreateInfo colorBlend{};
        colorBlend.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
        colorBlend.attachmentCount = 1;
        colorBlend.pAttachments = &blendAttachment;

        VkDynamicState dynamicStates[2]{VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
        VkPipelineDynamicStateCreateInfo dynamicState{};
        dynamicState.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
        dynamicState.dynamicStateCount = 2;
        dynamicState.pDynamicStates = dynamicStates;

        VkPipelineRenderingCreateInfo renderingInfo{};
        renderingInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachmentFormats = &colorFormat_;
        renderingInfo.depthAttachmentFormat = depthFormat_;

        VkGraphicsPipelineCreateInfo pipelineInfo{};
        pipelineInfo.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
        pipelineInfo.pNext = &renderingInfo;
        pipelineInfo.stageCount = 2;
        pipelineInfo.pStages = stages;
        pipelineInfo.pVertexInputState = &vertexInput;
        pipelineInfo.pInputAssemblyState = &inputAssembly;
        pipelineInfo.pViewportState = &viewportState;
        pipelineInfo.pRasterizationState = &rasterizer;
        pipelineInfo.pMultisampleState = &multisample;
        pipelineInfo.pDepthStencilState = &depthStencil;
        pipelineInfo.pColorBlendState = &colorBlend;
        pipelineInfo.pDynamicState = &dynamicState;
        pipelineInfo.layout = pipelineLayout_;

        const VkResult res = vkCreateGraphicsPipelines(
            device_, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &linePipeline_);

        vkDestroyShaderModule(device_, fragModule, nullptr);
        vkDestroyShaderModule(device_, vertModule, nullptr);

        return res == VK_SUCCESS;
    }

    std::uint32_t Pipeline3D::uploadMesh(
        const std::vector<Vertex3D> &vertices,
        const std::vector<std::uint32_t> &indices)
    {
        if (vertices.empty() || indices.empty() || commandPool_ == VK_NULL_HANDLE || graphicsQueue_ == VK_NULL_HANDLE)
        {
            return 0;
        }

        const VkDeviceSize vbSize = sizeof(Vertex3D) * vertices.size();
        const VkDeviceSize ibSize = sizeof(std::uint32_t) * indices.size();

        VkBuffer vbStaging = VK_NULL_HANDLE;
        VkDeviceMemory vbStagingMem = VK_NULL_HANDLE;
        VkBuffer ibStaging = VK_NULL_HANDLE;
        VkDeviceMemory ibStagingMem = VK_NULL_HANDLE;

        if (!createBuffer(vbSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          vbStaging, vbStagingMem) ||
            !createBuffer(ibSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          ibStaging, ibStagingMem))
        {
            if (vbStaging)
                vkDestroyBuffer(device_, vbStaging, nullptr);
            if (vbStagingMem)
                vkFreeMemory(device_, vbStagingMem, nullptr);
            if (ibStaging)
                vkDestroyBuffer(device_, ibStaging, nullptr);
            if (ibStagingMem)
                vkFreeMemory(device_, ibStagingMem, nullptr);
            return 0;
        }

        void *mapped = nullptr;
        vkMapMemory(device_, vbStagingMem, 0, vbSize, 0, &mapped);
        std::memcpy(mapped, vertices.data(), static_cast<std::size_t>(vbSize));
        vkUnmapMemory(device_, vbStagingMem);

        vkMapMemory(device_, ibStagingMem, 0, ibSize, 0, &mapped);
        std::memcpy(mapped, indices.data(), static_cast<std::size_t>(ibSize));
        vkUnmapMemory(device_, ibStagingMem);

        GpuMesh mesh{};
        mesh.indexCount = static_cast<std::uint32_t>(indices.size());

        if (!createBuffer(vbSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, mesh.vertexBuffer, mesh.vertexMemory) ||
            !createBuffer(ibSize, VK_BUFFER_USAGE_INDEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, mesh.indexBuffer, mesh.indexMemory))
        {
            vkDestroyBuffer(device_, vbStaging, nullptr);
            vkFreeMemory(device_, vbStagingMem, nullptr);
            vkDestroyBuffer(device_, ibStaging, nullptr);
            vkFreeMemory(device_, ibStagingMem, nullptr);
            if (mesh.vertexBuffer)
                vkDestroyBuffer(device_, mesh.vertexBuffer, nullptr);
            if (mesh.vertexMemory)
                vkFreeMemory(device_, mesh.vertexMemory, nullptr);
            if (mesh.indexBuffer)
                vkDestroyBuffer(device_, mesh.indexBuffer, nullptr);
            if (mesh.indexMemory)
                vkFreeMemory(device_, mesh.indexMemory, nullptr);
            return 0;
        }

        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = commandPool_;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = 1;

        VkCommandBuffer cmd = VK_NULL_HANDLE;
        vkAllocateCommandBuffers(device_, &allocInfo, &cmd);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(cmd, &beginInfo);

        VkBufferCopy vbCopy{};
        vbCopy.size = vbSize;
        vkCmdCopyBuffer(cmd, vbStaging, mesh.vertexBuffer, 1, &vbCopy);

        VkBufferCopy ibCopy{};
        ibCopy.size = ibSize;
        vkCmdCopyBuffer(cmd, ibStaging, mesh.indexBuffer, 1, &ibCopy);

        vkEndCommandBuffer(cmd);

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &cmd;

        vkQueueSubmit(graphicsQueue_, 1, &submitInfo, VK_NULL_HANDLE);
        vkQueueWaitIdle(graphicsQueue_);

        vkFreeCommandBuffers(device_, commandPool_, 1, &cmd);
        vkDestroyBuffer(device_, ibStaging, nullptr);
        vkFreeMemory(device_, ibStagingMem, nullptr);
        vkDestroyBuffer(device_, vbStaging, nullptr);
        vkFreeMemory(device_, vbStagingMem, nullptr);

        const std::uint32_t id = nextMeshId_++;
        meshes_[id] = mesh;
        return id;
    }

    std::uint32_t Pipeline3D::uploadLines(const std::vector<Vertex3D> &vertices)
    {
        if (vertices.empty() || commandPool_ == VK_NULL_HANDLE || graphicsQueue_ == VK_NULL_HANDLE)
        {
            return 0;
        }

        const VkDeviceSize vbSize = sizeof(Vertex3D) * vertices.size();

        VkBuffer staging = VK_NULL_HANDLE;
        VkDeviceMemory stagingMem = VK_NULL_HANDLE;
        if (!createBuffer(vbSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
                          VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT,
                          staging, stagingMem))
        {
            return 0;
        }

        void *mapped = nullptr;
        vkMapMemory(device_, stagingMem, 0, vbSize, 0, &mapped);
        std::memcpy(mapped, vertices.data(), static_cast<std::size_t>(vbSize));
        vkUnmapMemory(device_, stagingMem);

        GpuLineMesh mesh{};
        mesh.vertexCount = static_cast<std::uint32_t>(vertices.size());

        if (!createBuffer(vbSize, VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_TRANSFER_DST_BIT,
                          VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, mesh.vertexBuffer, mesh.vertexMemory))
        {
            vkDestroyBuffer(device_, staging, nullptr);
            vkFreeMemory(device_, stagingMem, nullptr);
            return 0;
        }

        VkCommandBufferAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
        allocInfo.commandPool = commandPool_;
        allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
        allocInfo.commandBufferCount = 1;

        VkCommandBuffer cmd = VK_NULL_HANDLE;
        vkAllocateCommandBuffers(device_, &allocInfo, &cmd);

        VkCommandBufferBeginInfo beginInfo{};
        beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
        beginInfo.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
        vkBeginCommandBuffer(cmd, &beginInfo);

        VkBufferCopy copy{};
        copy.size = vbSize;
        vkCmdCopyBuffer(cmd, staging, mesh.vertexBuffer, 1, &copy);

        vkEndCommandBuffer(cmd);

        VkSubmitInfo submitInfo{};
        submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        submitInfo.commandBufferCount = 1;
        submitInfo.pCommandBuffers = &cmd;

        vkQueueSubmit(graphicsQueue_, 1, &submitInfo, VK_NULL_HANDLE);
        vkQueueWaitIdle(graphicsQueue_);

        vkFreeCommandBuffers(device_, commandPool_, 1, &cmd);
        vkDestroyBuffer(device_, staging, nullptr);
        vkFreeMemory(device_, stagingMem, nullptr);

        const std::uint32_t id = nextLineMeshId_++;
        lineMeshes_[id] = mesh;
        return id;
    }

    void Pipeline3D::destroyMeshes()
    {
        if (device_ == VK_NULL_HANDLE)
        {
            return;
        }

        for (auto &[id, mesh] : lineMeshes_)
        {
            if (mesh.vertexBuffer != VK_NULL_HANDLE)
                vkDestroyBuffer(device_, mesh.vertexBuffer, nullptr);
            if (mesh.vertexMemory != VK_NULL_HANDLE)
                vkFreeMemory(device_, mesh.vertexMemory, nullptr);
        }
        lineMeshes_.clear();

        for (auto &[id, mesh] : meshes_)
        {
            if (mesh.indexBuffer != VK_NULL_HANDLE)
                vkDestroyBuffer(device_, mesh.indexBuffer, nullptr);
            if (mesh.indexMemory != VK_NULL_HANDLE)
                vkFreeMemory(device_, mesh.indexMemory, nullptr);
            if (mesh.vertexBuffer != VK_NULL_HANDLE)
                vkDestroyBuffer(device_, mesh.vertexBuffer, nullptr);
            if (mesh.vertexMemory != VK_NULL_HANDLE)
                vkFreeMemory(device_, mesh.vertexMemory, nullptr);
        }
        meshes_.clear();
    }

    void Pipeline3D::recordDraws(VkCommandBuffer cmd, const core::FrameData &frame) const
    {
        const bool useWire = frame.params.wireframe && hasWireframe_;
        VkPipeline triPipeline = useWire ? wireframePipeline_ : solidPipeline_;

        PushConstants3D pc{};
        pc.viewProj = frame.viewProj;
        pc.lightDir = core::math::Vec4{
            frame.params.lightDir.x,
            frame.params.lightDir.y,
            frame.params.lightDir.z,
            0.0f};

        if (triPipeline != VK_NULL_HANDLE)
        {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, triPipeline);

            for (const core::RenderItem &item : frame.drawList)
            {
                const auto it = meshes_.find(item.meshId);
                if (it == meshes_.end())
                {
                    continue;
                }

                const GpuMesh &mesh = it->second;
                pc.model = item.transform.modelMatrix();

                vkCmdPushConstants(
                    cmd,
                    pipelineLayout_,
                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                    0,
                    sizeof(PushConstants3D),
                    &pc);

                VkBuffer vb = mesh.vertexBuffer;
                VkDeviceSize offset = 0;
                vkCmdBindVertexBuffers(cmd, 0, 1, &vb, &offset);
                vkCmdBindIndexBuffer(cmd, mesh.indexBuffer, 0, VK_INDEX_TYPE_UINT32);
                vkCmdDrawIndexed(cmd, mesh.indexCount, 1, 0, 0, 0);
            }
        }

        if (linePipeline_ != VK_NULL_HANDLE && !lineMeshes_.empty())
        {
            vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, linePipeline_);

            for (const core::RenderItem &item : frame.drawList)
            {
                const auto it = lineMeshes_.find(item.meshId);
                if (it == lineMeshes_.end())
                {
                    continue;
                }

                const GpuLineMesh &mesh = it->second;
                pc.model = item.transform.modelMatrix();

                vkCmdPushConstants(
                    cmd,
                    pipelineLayout_,
                    VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT,
                    0,
                    sizeof(PushConstants3D),
                    &pc);

                VkBuffer vb = mesh.vertexBuffer;
                VkDeviceSize offset = 0;
                vkCmdBindVertexBuffers(cmd, 0, 1, &vb, &offset);
                vkCmdDraw(cmd, mesh.vertexCount, 1, 0, 0);
            }
        }
    }

    bool Pipeline3D::createBuffer(
        VkDeviceSize size,
        VkBufferUsageFlags usage,
        VkMemoryPropertyFlags properties,
        VkBuffer &outBuffer,
        VkDeviceMemory &outMemory) const
    {
        VkBufferCreateInfo bufInfo{};
        bufInfo.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
        bufInfo.size = size;
        bufInfo.usage = usage;
        bufInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateBuffer(device_, &bufInfo, nullptr, &outBuffer) != VK_SUCCESS)
        {
            return false;
        }

        VkMemoryRequirements memReq{};
        vkGetBufferMemoryRequirements(device_, outBuffer, &memReq);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memReq.size;
        allocInfo.memoryTypeIndex = findMemoryType(memReq.memoryTypeBits, properties);

        if (vkAllocateMemory(device_, &allocInfo, nullptr, &outMemory) != VK_SUCCESS)
        {
            vkDestroyBuffer(device_, outBuffer, nullptr);
            outBuffer = VK_NULL_HANDLE;
            return false;
        }

        vkBindBufferMemory(device_, outBuffer, outMemory, 0);
        return true;
    }

    std::uint32_t Pipeline3D::findMemoryType(
        std::uint32_t typeFilter,
        VkMemoryPropertyFlags properties) const
    {
        VkPhysicalDeviceMemoryProperties memProps{};
        vkGetPhysicalDeviceMemoryProperties(physicalDevice_, &memProps);

        for (std::uint32_t i = 0; i < memProps.memoryTypeCount; ++i)
        {
            const bool typeOk = (typeFilter & (1u << i)) != 0;
            const bool propsOk = (memProps.memoryTypes[i].propertyFlags & properties) == properties;
            if (typeOk && propsOk)
            {
                return i;
            }
        }
        return 0;
    }

} // namespace mech::render::scene