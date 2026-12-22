#include "viewportRt.hpp"

#include <algorithm>

namespace mech::render::scene
{

    namespace
    {

        void transitionImageLayout(
            VkCommandBuffer cmd,
            VkImage image,
            VkImageAspectFlags aspect,
            VkImageLayout oldLayout,
            VkImageLayout newLayout,
            VkPipelineStageFlags srcStage,
            VkAccessFlags srcAccess,
            VkPipelineStageFlags dstStage,
            VkAccessFlags dstAccess)
        {
            VkImageMemoryBarrier barrier{};
            barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
            barrier.srcAccessMask = srcAccess;
            barrier.dstAccessMask = dstAccess;
            barrier.oldLayout = oldLayout;
            barrier.newLayout = newLayout;
            barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
            barrier.image = image;
            barrier.subresourceRange.aspectMask = aspect;
            barrier.subresourceRange.baseMipLevel = 0;
            barrier.subresourceRange.levelCount = 1;
            barrier.subresourceRange.baseArrayLayer = 0;
            barrier.subresourceRange.layerCount = 1;

            vkCmdPipelineBarrier(
                cmd,
                srcStage,
                dstStage,
                0,
                0, nullptr,
                0, nullptr,
                1, &barrier);
        }

    } // namespace

    ViewportRt::~ViewportRt()
    {
        shutdown();
    }

    bool ViewportRt::init(const ViewportRtCreateInfo &info)
    {
        if (info.device == VK_NULL_HANDLE || info.physicalDevice == VK_NULL_HANDLE)
        {
            return false;
        }

        device_ = info.device;
        physicalDevice_ = info.physicalDevice;
        colorFormat_ = info.colorFormat;
        depthFormat_ = info.depthFormat;

        if (info.sampler != VK_NULL_HANDLE)
        {
            sampler_ = info.sampler;
            ownsSampler_ = false;
        }
        else
        {
            VkSamplerCreateInfo samplerInfo{};
            samplerInfo.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
            samplerInfo.magFilter = VK_FILTER_LINEAR;
            samplerInfo.minFilter = VK_FILTER_LINEAR;
            samplerInfo.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR;
            samplerInfo.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            samplerInfo.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            samplerInfo.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_EDGE;
            samplerInfo.maxLod = 1.0f;

            if (vkCreateSampler(device_, &samplerInfo, nullptr, &sampler_) != VK_SUCCESS)
            {
                shutdown();
                return false;
            }
            ownsSampler_ = true;
        }

        const std::uint32_t w = std::max<std::uint32_t>(1, info.width);
        const std::uint32_t h = std::max<std::uint32_t>(1, info.height);
        return createResources(w, h);
    }

    void ViewportRt::shutdown()
    {
        if (device_ == VK_NULL_HANDLE)
        {
            return;
        }

        destroyResources();

        if (ownsSampler_ && sampler_ != VK_NULL_HANDLE)
        {
            vkDestroySampler(device_, sampler_, nullptr);
            sampler_ = VK_NULL_HANDLE;
            ownsSampler_ = false;
        }

        device_ = VK_NULL_HANDLE;
        physicalDevice_ = VK_NULL_HANDLE;
    }

    bool ViewportRt::resize(std::uint32_t width, std::uint32_t height)
    {
        if (device_ == VK_NULL_HANDLE)
        {
            return false;
        }

        const std::uint32_t w = std::max<std::uint32_t>(1, width);
        const std::uint32_t h = std::max<std::uint32_t>(1, height);

        if (w == width_ && h == height_ && colorImage_ != VK_NULL_HANDLE)
        {
            return true;
        }

        vkDeviceWaitIdle(device_);
        destroyResources();
        return createResources(w, h);
    }

    bool ViewportRt::createResources(std::uint32_t width, std::uint32_t height)
    {
        width_ = width;
        height_ = height;

        const VkImageUsageFlags colorUsage =
            VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
        if (!createImage(
                width_, height_, colorFormat_, colorUsage,
                VK_IMAGE_ASPECT_COLOR_BIT, colorImage_, colorMemory_, colorView_))
        {
            destroyResources();
            return false;
        }

        const VkImageUsageFlags depthUsage = VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
        if (!createImage(
                width_, height_, depthFormat_, depthUsage,
                VK_IMAGE_ASPECT_DEPTH_BIT, depthImage_, depthMemory_, depthView_))
        {
            destroyResources();
            return false;
        }

        currentLayout_ = VK_IMAGE_LAYOUT_UNDEFINED;
        currentDepthLayout_ = VK_IMAGE_LAYOUT_UNDEFINED;
        imguiTextureId_ = nullptr;
        return true;
    }

    void ViewportRt::destroyResources()
    {
        if (device_ == VK_NULL_HANDLE)
        {
            return;
        }

        if (depthView_ != VK_NULL_HANDLE)
        {
            vkDestroyImageView(device_, depthView_, nullptr);
            depthView_ = VK_NULL_HANDLE;
        }
        if (depthImage_ != VK_NULL_HANDLE)
        {
            vkDestroyImage(device_, depthImage_, nullptr);
            depthImage_ = VK_NULL_HANDLE;
        }
        if (depthMemory_ != VK_NULL_HANDLE)
        {
            vkFreeMemory(device_, depthMemory_, nullptr);
            depthMemory_ = VK_NULL_HANDLE;
        }

        if (colorView_ != VK_NULL_HANDLE)
        {
            vkDestroyImageView(device_, colorView_, nullptr);
            colorView_ = VK_NULL_HANDLE;
        }
        if (colorImage_ != VK_NULL_HANDLE)
        {
            vkDestroyImage(device_, colorImage_, nullptr);
            colorImage_ = VK_NULL_HANDLE;
        }
        if (colorMemory_ != VK_NULL_HANDLE)
        {
            vkFreeMemory(device_, colorMemory_, nullptr);
            colorMemory_ = VK_NULL_HANDLE;
        }

        imguiTextureId_ = nullptr;
        currentLayout_ = VK_IMAGE_LAYOUT_UNDEFINED;
        currentDepthLayout_ = VK_IMAGE_LAYOUT_UNDEFINED;
        width_ = 0;
        height_ = 0;
    }

    bool ViewportRt::createImage(
        std::uint32_t width,
        std::uint32_t height,
        VkFormat format,
        VkImageUsageFlags usage,
        VkImageAspectFlags aspect,
        VkImage &outImage,
        VkDeviceMemory &outMemory,
        VkImageView &outView)
    {
        VkImageCreateInfo imageInfo{};
        imageInfo.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
        imageInfo.imageType = VK_IMAGE_TYPE_2D;
        imageInfo.extent.width = width;
        imageInfo.extent.height = height;
        imageInfo.extent.depth = 1;
        imageInfo.mipLevels = 1;
        imageInfo.arrayLayers = 1;
        imageInfo.format = format;
        imageInfo.tiling = VK_IMAGE_TILING_OPTIMAL;
        imageInfo.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        imageInfo.usage = usage;
        imageInfo.samples = VK_SAMPLE_COUNT_1_BIT;
        imageInfo.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

        if (vkCreateImage(device_, &imageInfo, nullptr, &outImage) != VK_SUCCESS)
        {
            return false;
        }

        VkMemoryRequirements memReq{};
        vkGetImageMemoryRequirements(device_, outImage, &memReq);

        VkMemoryAllocateInfo allocInfo{};
        allocInfo.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
        allocInfo.allocationSize = memReq.size;
        allocInfo.memoryTypeIndex = findMemoryType(
            memReq.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

        if (vkAllocateMemory(device_, &allocInfo, nullptr, &outMemory) != VK_SUCCESS)
        {
            return false;
        }

        vkBindImageMemory(device_, outImage, outMemory, 0);

        VkImageViewCreateInfo viewInfo{};
        viewInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        viewInfo.image = outImage;
        viewInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        viewInfo.format = format;
        viewInfo.subresourceRange.aspectMask = aspect;
        viewInfo.subresourceRange.baseMipLevel = 0;
        viewInfo.subresourceRange.levelCount = 1;
        viewInfo.subresourceRange.baseArrayLayer = 0;
        viewInfo.subresourceRange.layerCount = 1;

        return vkCreateImageView(device_, &viewInfo, nullptr, &outView) == VK_SUCCESS;
    }

    std::uint32_t ViewportRt::findMemoryType(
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

    void ViewportRt::cmdBeginOffscreen(VkCommandBuffer cmd, VkClearColorValue clearColor, float clearDepth) const
    {
        const VkPipelineStageFlags srcStage =
            (currentLayout_ == VK_IMAGE_LAYOUT_UNDEFINED)
                ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
                : VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
        const VkAccessFlags srcAccess =
            (currentLayout_ == VK_IMAGE_LAYOUT_UNDEFINED)
                ? 0
                : VK_ACCESS_SHADER_READ_BIT;

        transitionImageLayout(
            cmd,
            colorImage_,
            VK_IMAGE_ASPECT_COLOR_BIT,
            currentLayout_,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            srcStage,
            srcAccess,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT);
        currentLayout_ = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

        const VkPipelineStageFlags depthStages =
            VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT;
        const VkAccessFlags depthRWAccess =
            VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

        const VkPipelineStageFlags depthSrcStage =
            (currentDepthLayout_ == VK_IMAGE_LAYOUT_UNDEFINED)
                ? VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT
                : depthStages;
        const VkAccessFlags depthSrcAccess =
            (currentDepthLayout_ == VK_IMAGE_LAYOUT_UNDEFINED)
                ? 0
                : depthRWAccess;

        transitionImageLayout(
            cmd,
            depthImage_,
            VK_IMAGE_ASPECT_DEPTH_BIT,
            currentDepthLayout_,
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            depthSrcStage,
            depthSrcAccess,
            depthStages,
            depthRWAccess);
        currentDepthLayout_ = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;

        VkRenderingAttachmentInfo colorAttachment{};
        colorAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        colorAttachment.imageView = colorView_;
        colorAttachment.imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;
        colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        colorAttachment.clearValue.color = clearColor;

        VkRenderingAttachmentInfo depthAttachment{};
        depthAttachment.sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
        depthAttachment.imageView = depthView_;
        depthAttachment.imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
        depthAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        depthAttachment.storeOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
        depthAttachment.clearValue.depthStencil = {clearDepth, 0};

        VkRenderingInfo renderingInfo{};
        renderingInfo.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
        renderingInfo.renderArea.offset = {0, 0};
        renderingInfo.renderArea.extent = {width_, height_};
        renderingInfo.layerCount = 1;
        renderingInfo.colorAttachmentCount = 1;
        renderingInfo.pColorAttachments = &colorAttachment;
        renderingInfo.pDepthAttachment = &depthAttachment;

        vkCmdBeginRendering(cmd, &renderingInfo);
    }

    void ViewportRt::cmdEndOffscreen(VkCommandBuffer cmd) const
    {
        vkCmdEndRendering(cmd);

        transitionImageLayout(
            cmd,
            colorImage_,
            VK_IMAGE_ASPECT_COLOR_BIT,
            VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
            VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
            VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
            VK_ACCESS_SHADER_READ_BIT);
        currentLayout_ = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
    }

} // namespace mech::render::scene