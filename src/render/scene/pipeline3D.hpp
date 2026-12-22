#pragma once

#include "../../core/3DEngine.hpp"
#include <vulkan/vulkan.h>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace mech::render::scene
{

    struct Vertex3D
    {
        core::math::Vec3 position{0.0f, 0.0f, 0.0f};
        core::math::Vec3 normal{0.0f, 1.0f, 0.0f};
        core::math::Vec3 color{1.0f, 1.0f, 1.0f};
    };

    struct GpuMesh
    {
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
        VkBuffer indexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory indexMemory = VK_NULL_HANDLE;
        std::uint32_t indexCount = 0;
    };

    struct GpuLineMesh
    {
        VkBuffer vertexBuffer = VK_NULL_HANDLE;
        VkDeviceMemory vertexMemory = VK_NULL_HANDLE;
        std::uint32_t vertexCount = 0;
    };

    struct PushConstants3D
    {
        core::math::Mat4 viewProj = core::math::Mat4::identity();
        core::math::Mat4 model = core::math::Mat4::identity();
        core::math::Vec4 lightDir{-0.4f, -0.8f, -0.45f, 0.0f};
    };

    struct Pipeline3DCreateInfo
    {
        VkDevice device = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkQueue graphicsQueue = VK_NULL_HANDLE;
        VkCommandPool commandPool = VK_NULL_HANDLE;
        VkFormat colorFormat = VK_FORMAT_R8G8B8A8_UNORM;
        VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;
        std::string vertSpvPath;
        std::string fragSpvPath;
        bool supportsFillModeNonSolid = false;
    };

    class Pipeline3D
    {
    public:
        Pipeline3D() = default;
        ~Pipeline3D();

        Pipeline3D(const Pipeline3D &) = delete;
        Pipeline3D &operator=(const Pipeline3D &) = delete;

        bool init(const Pipeline3DCreateInfo &info);
        void shutdown();

        std::uint32_t uploadMesh(const std::vector<Vertex3D> &vertices, const std::vector<std::uint32_t> &indices);
        std::uint32_t uploadLines(const std::vector<Vertex3D> &vertices);
        void destroyMeshes();

        void recordDraws(VkCommandBuffer cmd, const core::FrameData &frame) const;

    private:
        VkShaderModule createShaderModule(const std::vector<char> &spirv) const;
        bool createPipelineLayout();
        bool createGraphicsPipeline(const std::string &vertSpvPath, const std::string &fragSpvPath, bool wireframe);
        bool createLinePipeline(const std::string &vertSpvPath, const std::string &fragSpvPath);

        bool createBuffer(
            VkDeviceSize size,
            VkBufferUsageFlags usage,
            VkMemoryPropertyFlags properties,
            VkBuffer &outBuffer,
            VkDeviceMemory &outMemory) const;

        std::uint32_t findMemoryType(std::uint32_t typeFilter, VkMemoryPropertyFlags properties) const;

        VkDevice device_ = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
        VkQueue graphicsQueue_ = VK_NULL_HANDLE;
        VkCommandPool commandPool_ = VK_NULL_HANDLE;

        VkFormat colorFormat_ = VK_FORMAT_R8G8B8A8_UNORM;
        VkFormat depthFormat_ = VK_FORMAT_D32_SFLOAT;

        VkPipelineLayout pipelineLayout_ = VK_NULL_HANDLE;
        VkPipeline solidPipeline_ = VK_NULL_HANDLE;
        VkPipeline wireframePipeline_ = VK_NULL_HANDLE;
        VkPipeline linePipeline_ = VK_NULL_HANDLE;
        bool hasWireframe_ = false;

        std::unordered_map<std::uint32_t, GpuMesh> meshes_;
        std::uint32_t nextMeshId_ = 1;

        std::unordered_map<std::uint32_t, GpuLineMesh> lineMeshes_;
        std::uint32_t nextLineMeshId_ = 1000000;
    };

} // namespace mech::render::scene