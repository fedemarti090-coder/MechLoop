#pragma once

#include <vulkan/vulkan.h>
#include <cstdint>

namespace mech::render::scene
{

    struct ViewportRtCreateInfo
    {
        VkDevice device = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
        VkSampler sampler = VK_NULL_HANDLE;
        VkFormat colorFormat = VK_FORMAT_R8G8B8A8_UNORM;
        VkFormat depthFormat = VK_FORMAT_D32_SFLOAT;
        std::uint32_t width = 1280;
        std::uint32_t height = 720;
    };

    class ViewportRt
    {
    public:
        ViewportRt() = default;
        ~ViewportRt();

        ViewportRt(const ViewportRt &) = delete;
        ViewportRt &operator=(const ViewportRt &) = delete;

        bool init(const ViewportRtCreateInfo &info);
        void shutdown();

        bool resize(std::uint32_t width, std::uint32_t height);

        void cmdBeginOffscreen(VkCommandBuffer cmd, VkClearColorValue clearColor, float clearDepth = 1.0f) const;
        void cmdEndOffscreen(VkCommandBuffer cmd) const;

        std::uint32_t width() const noexcept { return width_; }
        std::uint32_t height() const noexcept { return height_; }
        VkFormat colorFormat() const noexcept { return colorFormat_; }
        VkFormat depthFormat() const noexcept { return depthFormat_; }

        VkImage colorImage() const noexcept { return colorImage_; }
        VkImageView colorImageView() const noexcept { return colorView_; }
        VkImageView depthImageView() const noexcept { return depthView_; }
        VkSampler sampler() const noexcept { return sampler_; }

        void setImGuiTextureId(void *textureId) noexcept { imguiTextureId_ = textureId; }
        void *imguiTextureId() const noexcept { return imguiTextureId_; }

    private:
        bool createResources(std::uint32_t width, std::uint32_t height);
        void destroyResources();

        bool createImage(
            std::uint32_t width,
            std::uint32_t height,
            VkFormat format,
            VkImageUsageFlags usage,
            VkImageAspectFlags aspect,
            VkImage &outImage,
            VkDeviceMemory &outMemory,
            VkImageView &outView);

        std::uint32_t findMemoryType(std::uint32_t typeFilter, VkMemoryPropertyFlags properties) const;

        VkDevice device_ = VK_NULL_HANDLE;
        VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;

        VkFormat colorFormat_ = VK_FORMAT_R8G8B8A8_UNORM;
        VkFormat depthFormat_ = VK_FORMAT_D32_SFLOAT;

        std::uint32_t width_ = 0;
        std::uint32_t height_ = 0;

        VkImage colorImage_ = VK_NULL_HANDLE;
        VkDeviceMemory colorMemory_ = VK_NULL_HANDLE;
        VkImageView colorView_ = VK_NULL_HANDLE;

        VkImage depthImage_ = VK_NULL_HANDLE;
        VkDeviceMemory depthMemory_ = VK_NULL_HANDLE;
        VkImageView depthView_ = VK_NULL_HANDLE;

        bool ownsSampler_ = false;
        VkSampler sampler_ = VK_NULL_HANDLE;
        void *imguiTextureId_ = nullptr;

        mutable VkImageLayout currentLayout_ = VK_IMAGE_LAYOUT_UNDEFINED;
        mutable VkImageLayout currentDepthLayout_ = VK_IMAGE_LAYOUT_UNDEFINED;
    };

} // namespace mech::render::scene