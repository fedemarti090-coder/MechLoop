#include "VulkanRender.hpp"

#include <algorithm>
#include <stdexcept>
#include <map>
#include <cstdio>
#include <iostream>
#include <cmath>

uint32_t WinINIT::findGraphicsQueueFamily(VkPhysicalDevice device)
{
    uint32_t queueFamilyCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, nullptr);

    std::vector<VkQueueFamilyProperties> queueFamilies(queueFamilyCount);
    vkGetPhysicalDeviceQueueFamilyProperties(device, &queueFamilyCount, queueFamilies.data());

    for (uint32_t i = 0; i < queueFamilyCount; ++i)
    {
        if (queueFamilies[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)
        {
            return i;
        }
    }

    throw std::runtime_error("[VULKAN] Nessuna coda grafica trovata sulla GPU!");
}

WinINIT::SwapChainSupportDetails WinINIT::querySwapChainSupport(VkPhysicalDevice device)
{
    SwapChainSupportDetails details;

    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(device, surface, &details.capabilities);

    uint32_t formatCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, nullptr);

    if (formatCount != 0)
    {
        details.formats.resize(formatCount);
        vkGetPhysicalDeviceSurfaceFormatsKHR(device, surface, &formatCount, details.formats.data());
    }

    uint32_t presentModeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, nullptr);

    if (presentModeCount != 0)
    {
        details.presentModes.resize(presentModeCount);
        vkGetPhysicalDeviceSurfacePresentModesKHR(device, surface, &presentModeCount, details.presentModes.data());
    }

    return details;
}

VkSurfaceFormatKHR WinINIT::chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR> &availableFormats)
{
    for (const auto &availableFormat : availableFormats)
    {
        if (availableFormat.format == VK_FORMAT_B8G8R8A8_SRGB &&
            availableFormat.colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR)
        {
            return availableFormat;
        }
    }

    return availableFormats[0];
}

VkPresentModeKHR WinINIT::chooseSwapPresentMode(const std::vector<VkPresentModeKHR> &availablePresentModes)
{
    for (const auto &availablePresentMode : availablePresentModes)
    {
        if (availablePresentMode == VK_PRESENT_MODE_FIFO_KHR)
        {
            return availablePresentMode;
        }
    }
    return VK_PRESENT_MODE_IMMEDIATE_KHR;
}

VkExtent2D WinINIT::chooseSwapExtent(const VkSurfaceCapabilitiesKHR &capabilities)
{
    if (capabilities.currentExtent.width != UINT32_MAX)
    {
        return capabilities.currentExtent;
    }

    VkExtent2D actualExtent = {
        static_cast<uint32_t>(width),
        static_cast<uint32_t>(height)};
    actualExtent.width = std::max(
        capabilities.minImageExtent.width,
        std::min(capabilities.maxImageExtent.width, actualExtent.width));
    actualExtent.height = std::max(
        capabilities.minImageExtent.height,
        std::min(capabilities.maxImageExtent.height, actualExtent.height));
    return actualExtent;
}

void WinINIT::createSwapChain()
{
    SwapChainSupportDetails swapChainSupport = querySwapChainSupport(physicalDevice);

    VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
    VkPresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
    VkExtent2D extent = chooseSwapExtent(swapChainSupport.capabilities);

    uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;

    if (swapChainSupport.capabilities.maxImageCount > 0 &&
        imageCount > swapChainSupport.capabilities.maxImageCount)
    {
        imageCount = swapChainSupport.capabilities.maxImageCount;
    }

    VkSwapchainCreateInfoKHR createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
    createInfo.surface = surface;
    createInfo.minImageCount = imageCount;
    createInfo.imageFormat = surfaceFormat.format;
    createInfo.imageColorSpace = surfaceFormat.colorSpace;
    createInfo.imageExtent = extent;
    createInfo.imageArrayLayers = 1;
    createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
    createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = VK_NULL_HANDLE;

    if (vkCreateSwapchainKHR(device, &createInfo, nullptr, &swapChain) != VK_SUCCESS)
    {
        throw std::runtime_error("[VULKAN] Impossibile creare la Swapchain!");
    }

    vkGetSwapchainImagesKHR(device, swapChain, &imageCount, nullptr);
    swapChainImages.resize(imageCount);
    vkGetSwapchainImagesKHR(device, swapChain, &imageCount, swapChainImages.data());

    swapChainImageFormat = surfaceFormat.format;
    swapChainExtent = extent;
}

void WinINIT::createCommandPool()
{
    VkCommandPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    poolInfo.queueFamilyIndex = graphicsQueueFamilyIndex;

    if (vkCreateCommandPool(device, &poolInfo, nullptr, &commandPool) != VK_SUCCESS)
    {
        throw std::runtime_error("[VULKAN] Impossibile creare command Pool");
    }
}

void WinINIT::createCommandBuffers()
{
    commandBuffers.resize(swapChainImages.size());

    VkCommandBufferAllocateInfo allocInfo{};
    allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    allocInfo.commandPool = commandPool;
    allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    allocInfo.commandBufferCount = static_cast<uint32_t>(commandBuffers.size());

    if (vkAllocateCommandBuffers(device, &allocInfo, commandBuffers.data()) != VK_SUCCESS)
    {
        throw std::runtime_error("[VULKAN] Impossibile allocare i Command Buffer!");
    }
}

void WinINIT::createRenderPass()
{
    VkAttachmentDescription colorAttachment{};
    colorAttachment.format = swapChainImageFormat;
    colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT;
    colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
    colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
    colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

    VkAttachmentReference colorAttachmentRef{};
    colorAttachmentRef.attachment = 0;
    colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

    VkSubpassDescription subpass{};
    subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
    subpass.colorAttachmentCount = 1;
    subpass.pColorAttachments = &colorAttachmentRef;

    VkSubpassDependency dependency{};
    dependency.srcSubpass = VK_SUBPASS_EXTERNAL;
    dependency.dstSubpass = 0;
    dependency.srcStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.srcAccessMask = 0;
    dependency.dstStageMask = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT;
    dependency.dstAccessMask = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT;

    VkRenderPassCreateInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
    renderPassInfo.attachmentCount = 1;
    renderPassInfo.pAttachments = &colorAttachment;
    renderPassInfo.subpassCount = 1;
    renderPassInfo.pSubpasses = &subpass;
    renderPassInfo.dependencyCount = 1;
    renderPassInfo.pDependencies = &dependency;

    if (vkCreateRenderPass(device, &renderPassInfo, nullptr, &renderPass) != VK_SUCCESS)
    {
        throw std::runtime_error("[VULKAN] Impossibile creare il Render Pass!");
    }
}

void WinINIT::createImageViews()
{
    swapChainImageViews.resize(swapChainImages.size());

    for (size_t i = 0; i < swapChainImages.size(); ++i)
    {
        VkImageViewCreateInfo createInfo{};
        createInfo.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
        createInfo.image = swapChainImages[i];
        createInfo.viewType = VK_IMAGE_VIEW_TYPE_2D;
        createInfo.format = swapChainImageFormat;
        createInfo.components.r = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.g = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.b = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.components.a = VK_COMPONENT_SWIZZLE_IDENTITY;
        createInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        createInfo.subresourceRange.baseMipLevel = 0;
        createInfo.subresourceRange.levelCount = 1;
        createInfo.subresourceRange.baseArrayLayer = 0;
        createInfo.subresourceRange.layerCount = 1;

        if (vkCreateImageView(device, &createInfo, nullptr, &swapChainImageViews[i]) != VK_SUCCESS)
        {
            throw std::runtime_error("[VULKAN] Impossibile creare una Image View della Swapchain!");
        }
    }
}

void WinINIT::createFramebuffers()
{
    swapChainFramebuffers.resize(swapChainImageViews.size());

    for (size_t i = 0; i < swapChainImageViews.size(); ++i)
    {
        VkImageView attachments[] = {
            swapChainImageViews[i]};

        VkFramebufferCreateInfo framebufferInfo{};
        framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
        framebufferInfo.renderPass = renderPass;
        framebufferInfo.attachmentCount = 1;
        framebufferInfo.pAttachments = attachments;
        framebufferInfo.width = swapChainExtent.width;
        framebufferInfo.height = swapChainExtent.height;
        framebufferInfo.layers = 1;

        if (vkCreateFramebuffer(device, &framebufferInfo, nullptr, &swapChainFramebuffers[i]) != VK_SUCCESS)
        {
            throw std::runtime_error("[VULKAN] Impossibile creare un Framebuffer!");
        }
    }
}

void WinINIT::createSyncObjects()
{
    imageAvailableSemaphores.resize(MAX_FRAMES_IN_FLIGHT);
    inFlightFences.resize(MAX_FRAMES_IN_FLIGHT);
    renderFinishedSemaphores.resize(swapChainImages.size());

    VkSemaphoreCreateInfo semaphoreInfo{};
    semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (int i = 0; i < MAX_FRAMES_IN_FLIGHT; ++i)
    {
        if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &imageAvailableSemaphores[i]) != VK_SUCCESS ||
            vkCreateFence(device, &fenceInfo, nullptr, &inFlightFences[i]) != VK_SUCCESS)
        {
            throw std::runtime_error("[VULKAN] Impossibile creare i semafori o fence di frame!");
        }
    }

    for (size_t i = 0; i < renderFinishedSemaphores.size(); ++i)
    {
        if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]) != VK_SUCCESS)
        {
            throw std::runtime_error("[VULKAN] Impossibile creare i semafori di render finished!");
        }
    }
}

bool WinINIT::checkDeviceExtensionSupport(VkPhysicalDevice device)
{
    uint32_t extensionCount = 0;
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);

    std::vector<VkExtensionProperties> availableExtensions(extensionCount);
    vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, availableExtensions.data());

    for (const auto &ext : availableExtensions)
    {
        if (std::string_view(ext.extensionName) == VK_KHR_SWAPCHAIN_EXTENSION_NAME)
        {
            return true;
        }
    }
    return false;
}

int WinINIT::rateDeviceSuitability(VkPhysicalDevice device)
{
    VkPhysicalDeviceProperties properties;
    VkPhysicalDeviceFeatures features;
    vkGetPhysicalDeviceProperties(device, &properties);
    vkGetPhysicalDeviceFeatures(device, &features);

    try
    {
        findGraphicsQueueFamily(device);
    }
    catch (...)
    {
        return 0;
    }

    if (!checkDeviceExtensionSupport(device))
    {
        return 0;
    }

    SwapChainSupportDetails swapChainSupport = querySwapChainSupport(device);
    if (swapChainSupport.formats.empty() || swapChainSupport.presentModes.empty())
    {
        return 0;
    }

    int score = 0;

    if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU)
    {
        score += 1000;
    }
    else if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU)
    {
        score += 500;
    }
    else if (properties.deviceType == VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU)
    {
        score += 100;
    }

    score += static_cast<int>(properties.limits.maxImageDimension2D / 1024);

    return score;
}

VkPhysicalDevice WinINIT::pickPhysicalDevice(const std::vector<VkPhysicalDevice> &devices)
{
    std::multimap<int, VkPhysicalDevice> candidates;

    for (const auto &device : devices)
    {
        int score = rateDeviceSuitability(device);
        if (score > 0)
        {
            candidates.insert(std::make_pair(score, device));
        }
    }

    if (candidates.empty() || candidates.rbegin()->first <= 0)
    {
        throw std::runtime_error("Nessuna GPU compatibile con Vulkan e Swapchain trovata!");
    }

    int bestScore = candidates.rbegin()->first;
    VkPhysicalDevice bestDevice = candidates.rbegin()->second;
    logSelectedGPU(bestDevice, bestScore);

    return bestDevice;
}

void WinINIT::initVulkan(HWND hwnd, HINSTANCE hInstance)
{
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Win32 Vulkan App";
    appInfo.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
    appInfo.apiVersion = VK_API_VERSION_1_3;

    std::vector<const char *> extensions = {
        VK_KHR_SURFACE_EXTENSION_NAME,
        VK_KHR_WIN32_SURFACE_EXTENSION_NAME};

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;
    createInfo.enabledExtensionCount = static_cast<uint32_t>(extensions.size());
    createInfo.ppEnabledExtensionNames = extensions.data();

    if (vkCreateInstance(&createInfo, nullptr, &instance) != VK_SUCCESS)
    {
        throw std::runtime_error("[VULKAN] Impossibile creare l'istanza Vulkan!");
    }

    VkWin32SurfaceCreateInfoKHR surfaceCreateInfo{};
    surfaceCreateInfo.sType = VK_STRUCTURE_TYPE_WIN32_SURFACE_CREATE_INFO_KHR;
    surfaceCreateInfo.hwnd = hwnd;
    surfaceCreateInfo.hinstance = hInstance;

    if (vkCreateWin32SurfaceKHR(instance, &surfaceCreateInfo, nullptr, &surface) != VK_SUCCESS)
    {
        throw std::runtime_error("[VULKAN] Impossibile creare la superficie Vulkan per Win32!");
    }

    uint32_t deviceCount = 0;
    vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    if (deviceCount == 0)
    {
        throw std::runtime_error("[VULKAN] Nessuna scheda video con supporto Vulkan trovata!");
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
    physicalDevice = pickPhysicalDevice(devices);

    graphicsQueueFamilyIndex = findGraphicsQueueFamily(physicalDevice);

    float queuePriority = 1.0f;
    VkDeviceQueueCreateInfo queueCreateInfo{};
    queueCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
    queueCreateInfo.queueFamilyIndex = graphicsQueueFamilyIndex;
    queueCreateInfo.queueCount = 1;
    queueCreateInfo.pQueuePriorities = &queuePriority;

    std::vector<const char *> deviceExtensions = {
        VK_KHR_SWAPCHAIN_EXTENSION_NAME};

    VkPhysicalDeviceVulkan13Features features13{};
    features13.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES;
    features13.dynamicRendering = VK_TRUE;

    VkPhysicalDeviceFeatures2 features2{};
    features2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2;
    features2.pNext = &features13;
    vkGetPhysicalDeviceFeatures2(physicalDevice, &features2);

    features13.pNext = nullptr;

    VkDeviceCreateInfo deviceCreateInfo{};
    deviceCreateInfo.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
    deviceCreateInfo.pNext = &features13;
    deviceCreateInfo.queueCreateInfoCount = 1;
    deviceCreateInfo.pQueueCreateInfos = &queueCreateInfo;
    deviceCreateInfo.enabledExtensionCount = static_cast<uint32_t>(deviceExtensions.size());
    deviceCreateInfo.ppEnabledExtensionNames = deviceExtensions.data();
    deviceCreateInfo.pEnabledFeatures = nullptr;

    if (vkCreateDevice(physicalDevice, &deviceCreateInfo, nullptr, &device) != VK_SUCCESS)
    {
        throw std::runtime_error("[VULKAN] Impossibile creare il Logical Device di Vulkan!");
    }

    vkGetDeviceQueue(device, graphicsQueueFamilyIndex, 0, &graphicsQueue);
    createSwapChain();
    createImageViews();
    createRenderPass();
    createFramebuffers();
    createCommandPool();
    createCommandBuffers();
    createSyncObjects();

    initImGui();

    //--------------------------3DRender//--------------------------

    engine3D.init();
    engine3D.setViewportSize(swapChainExtent.width, swapChainExtent.height);

    mech::render::scene::ViewportRtCreateInfo vpInfo{};
    vpInfo.device = device;
    vpInfo.physicalDevice = physicalDevice;
    vpInfo.colorFormat = VK_FORMAT_R8G8B8A8_UNORM;
    vpInfo.depthFormat = VK_FORMAT_D32_SFLOAT;
    vpInfo.width = swapChainExtent.width;
    vpInfo.height = swapChainExtent.height;
    if (!viewportRt.init(vpInfo))
    {
        throw std::runtime_error("[VULKAN] Impossibile creare ViewportRt!");
    }

    registerViewportImGuiTexture();

    mech::render::scene::Pipeline3DCreateInfo pipeInfo{};
    pipeInfo.device = device;
    pipeInfo.physicalDevice = physicalDevice;
    pipeInfo.graphicsQueue = graphicsQueue;
    pipeInfo.commandPool = commandPool;
    pipeInfo.colorFormat = viewportRt.colorFormat();
    pipeInfo.depthFormat = viewportRt.depthFormat();
    pipeInfo.vertSpvPath = "src/shaders/build/scene3d.vert.spv";
    pipeInfo.fragSpvPath = "src/shaders/build/scene3d.frag.spv";
    pipeInfo.supportsFillModeNonSolid = false;
    if (!pipeline3D.init(pipeInfo))
    {
        throw std::runtime_error("[VULKAN] Impossibile creare Pipeline3D!");
    }

    buildScene();
}

void WinINIT::cleanupVulkan()
{
    if (device != VK_NULL_HANDLE)
    {
        vkDeviceWaitIdle(device);

        pipeline3D.shutdown();
        releaseViewportImGuiTexture();
        viewportRt.shutdown();
        engine3D.shutdown();

        cleanupImGui();
    }

    destroySyncObjects();

    if (!commandBuffers.empty() && commandPool != VK_NULL_HANDLE && device != VK_NULL_HANDLE)
    {
        vkFreeCommandBuffers(device, commandPool, static_cast<uint32_t>(commandBuffers.size()), commandBuffers.data());
        commandBuffers.clear();
    }

    cleanupSwapChain();

    if (renderPass != VK_NULL_HANDLE && device != VK_NULL_HANDLE)
    {
        vkDestroyRenderPass(device, renderPass, nullptr);
        renderPass = VK_NULL_HANDLE;
    }

    if (commandPool != VK_NULL_HANDLE && device != VK_NULL_HANDLE)
    {
        vkDestroyCommandPool(device, commandPool, nullptr);
        commandPool = VK_NULL_HANDLE;
    }

    if (device != VK_NULL_HANDLE)
    {
        vkDestroyDevice(device, nullptr);
        device = VK_NULL_HANDLE;
    }

    if (surface != VK_NULL_HANDLE && instance != VK_NULL_HANDLE)
    {
        vkDestroySurfaceKHR(instance, surface, nullptr);
        surface = VK_NULL_HANDLE;
    }

    if (instance != VK_NULL_HANDLE)
    {
        vkDestroyInstance(instance, nullptr);
        instance = VK_NULL_HANDLE;
    }

    graphicsQueue = VK_NULL_HANDLE;
    physicalDevice = VK_NULL_HANDLE;
    graphicsQueueFamilyIndex = 0;
    currentFrame = 0;
    framebufferResized = false;
}

LRESULT CALLBACK WinINIT::WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    WinINIT *app = reinterpret_cast<WinINIT *>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));

    if (uMsg == WM_NCCREATE)
    {
        CREATESTRUCTW *createStruct = reinterpret_cast<CREATESTRUCTW *>(lParam);
        app = static_cast<WinINIT *>(createStruct->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
    }

    if (app != nullptr && uMsg == WM_MOUSEWHEEL && app->viewportHovered_)
    {
        const float wheelDelta =
            static_cast<float>(GET_WHEEL_DELTA_WPARAM(wParam)) / static_cast<float>(WHEEL_DELTA);
        const float factor = 1.0f - wheelDelta * 0.12f;
        app->orbitDistance_ = std::clamp(app->orbitDistance_ * factor, 0.5f, 80.0f);
        app->applyOrbitCamera();
        return 0;
    }

    const bool imguiConsumed = forwardImGuiWndProc(hwnd, uMsg, wParam, lParam);

    if (app != nullptr && app->imguiInitialized)
    {
        switch (uMsg)
        {
        case WM_RBUTTONDOWN:
            if (app->viewportHovered_)
            {
                app->cameraDragging_ = true;
                app->panning_ = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
                GetCursorPos(&app->lastMousePos_);
                SetCapture(hwnd);
                return 0;
            }
            break;

        case WM_MBUTTONDOWN:
            if (app->viewportHovered_)
            {
                app->cameraDragging_ = true;
                app->panning_ = true;
                GetCursorPos(&app->lastMousePos_);
                SetCapture(hwnd);
                return 0;
            }
            break;

        case WM_RBUTTONUP:
        case WM_MBUTTONUP:
            if (app->cameraDragging_)
            {
                app->cameraDragging_ = false;
                app->panning_ = false;
                if (GetCapture() == hwnd)
                {
                    ReleaseCapture();
                }
                return 0;
            }
            break;

        case WM_CAPTURECHANGED:
            if (reinterpret_cast<HWND>(lParam) != hwnd)
            {
                app->cameraDragging_ = false;
                app->panning_ = false;
            }
            break;

        case WM_KILLFOCUS:
            app->cameraDragging_ = false;
            app->panning_ = false;
            if (GetCapture() == hwnd)
            {
                ReleaseCapture();
            }
            break;

        case WM_MOUSEMOVE:
            if (app->cameraDragging_)
            {
                POINT current{};
                GetCursorPos(&current);
                const float dx = static_cast<float>(current.x - app->lastMousePos_.x);
                const float dy = static_cast<float>(current.y - app->lastMousePos_.y);
                app->lastMousePos_ = current;

                if (app->panning_)
                {
                    const auto &cam = app->engine3D.camera();
                    const auto fwd = cam.forward();
                    const auto right = mech::core::math::normalize(mech::core::math::cross(fwd, cam.worldUp));
                    const auto up = mech::core::math::normalize(mech::core::math::cross(right, fwd));
                    const float panScale = app->orbitDistance_ * 0.0025f;

                    app->orbitTarget_ -= right * (dx * panScale);
                    app->orbitTarget_ += up * (dy * panScale);
                }
                else
                {
                    app->orbitYawDeg_ -= dx * 0.35f;
                    app->orbitPitchDeg_ = std::clamp(app->orbitPitchDeg_ - dy * 0.35f, -85.0f, 85.0f);
                }

                app->applyOrbitCamera();
                return 0;
            }
            break;
        }
    }

    if (imguiConsumed)
    {
        return true;
    }

    switch (uMsg)
    {
    case WM_SIZE:
        if (app != nullptr)
        {
            const int newWidth = LOWORD(lParam);
            const int newHeight = HIWORD(lParam);
            if (wParam != SIZE_MINIMIZED && newWidth > 0 && newHeight > 0)
            {
                app->width = newWidth;
                app->height = newHeight;
                app->framebufferResized = true;
            }
        }
        return 0;

    case WM_EXITSIZEMOVE:
        if (app != nullptr && app->device != VK_NULL_HANDLE && app->swapChain != VK_NULL_HANDLE)
        {
            app->framebufferResized = true;
        }
        return 0;

    case WM_DESTROY:
        if (GetCapture() == hwnd)
        {
            ReleaseCapture();
        }
        PostQuitMessage(0);
        return 0;

    case WM_PAINT:
        ValidateRect(hwnd, nullptr);
        return 0;
    }

    return DefWindowProc(hwnd, uMsg, wParam, lParam);
}

int WinINIT::Run(HINSTANCE hInstance, int nCmdShow)
{

    const wchar_t CLASS_NAME[] = L"Vulkan Window Class";

    WNDCLASSW wc{};
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = CLASS_NAME;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);

    RegisterClassW(&wc);
    HWND hwnd = CreateWindowExW(
        0, CLASS_NAME, L"MechLoop / Sim",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, width, height,
        nullptr, nullptr, hInstance, this);

    if (hwnd == nullptr)
    {
        return 0;
    }

    windowHandle = hwnd;
    ShowWindow(hwnd, nCmdShow);
    try
    {
        initVulkan(hwnd, hInstance);
    }
    catch (const std::exception &e)
    {
        MessageBoxA(hwnd, e.what(), "Errore Critico Vulkan", MB_OK | MB_ICONERROR);
        cleanupVulkan();
        return -1;
    }

    MSG msg{};
    bool isRunning = true;

    while (isRunning)
    {
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                isRunning = false;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (isRunning)
        {
            try
            {
                drawFrame();
            }
            catch (const std::exception &e)
            {
                MessageBoxA(hwnd, e.what(), "Errore Render Loop", MB_OK | MB_ICONERROR);
                break;
            }
        }
    }

    cleanupVulkan();

    return static_cast<int>(msg.wParam);
}

//-------------------------------------------------------------------------------------------------------------------------
//-------------------------------------------------- Fase 1 ---------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------

void WinINIT::logSelectedGPU(VkPhysicalDevice device, int score)
{
#ifdef _DEBUG
    VkPhysicalDeviceProperties properties{};
    vkGetPhysicalDeviceProperties(device, &properties);

    const char *typeStr = "Unknown";
    switch (properties.deviceType)
    {
    case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
        typeStr = "Discrete GPU";
        break;
    case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
        typeStr = "Integrated GPU";
        break;
    case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU:
        typeStr = "Virtual GPU";
        break;
    case VK_PHYSICAL_DEVICE_TYPE_CPU:
        typeStr = "CPU";
        break;
    default:
        break;
    }

    char buffer[512];
    std::snprintf(
        buffer,
        sizeof(buffer),
        "[MechLoop Vulkan] GPU selezionata: %s (%s) | Score: %d | API: %u.%u.%u\n",
        properties.deviceName,
        typeStr,
        score,
        VK_API_VERSION_MAJOR(properties.apiVersion),
        VK_API_VERSION_MINOR(properties.apiVersion),
        VK_API_VERSION_PATCH(properties.apiVersion));
    OutputDebugStringA(buffer);
#else
    (void)device;
    (void)score;
#endif
}

void WinINIT::recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex)
{
    VkCommandBufferBeginInfo beginInfo{};
    beginInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS)
    {
        throw std::runtime_error("Impossibile iniziare la registrazione del Command Buffer!");
    }

    if (viewportRt.width() > 0 && viewportRt.height() > 0)
    {
        VkClearColorValue clear3D{{currentFrameData.params.clearColor.x,
                                   currentFrameData.params.clearColor.y,
                                   currentFrameData.params.clearColor.z,
                                   1.0f}};
        viewportRt.cmdBeginOffscreen(commandBuffer, clear3D, 1.0f);

        VkViewport vp{};
        vp.x = 0.0f;
        vp.y = 0.0f;
        vp.width = static_cast<float>(viewportRt.width());
        vp.height = static_cast<float>(viewportRt.height());
        vp.minDepth = 0.0f;
        vp.maxDepth = 1.0f;
        vkCmdSetViewport(commandBuffer, 0, 1, &vp);

        VkRect2D scissor{};
        scissor.offset = {0, 0};
        scissor.extent = VkExtent2D{viewportRt.width(), viewportRt.height()};
        vkCmdSetScissor(commandBuffer, 0, 1, &scissor);

        pipeline3D.recordDraws(commandBuffer, currentFrameData);
        viewportRt.cmdEndOffscreen(commandBuffer);
    }

    VkRenderPassBeginInfo renderPassInfo{};
    renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    renderPassInfo.renderPass = renderPass;
    renderPassInfo.framebuffer = swapChainFramebuffers[imageIndex];
    renderPassInfo.renderArea.offset = {0, 0};
    renderPassInfo.renderArea.extent = swapChainExtent;

    VkClearValue clearColor{};
    clearColor.color = {{0.05f, 0.05f, 0.07f, 1.0f}};
    renderPassInfo.clearValueCount = 1;
    renderPassInfo.pClearValues = &clearColor;

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    if (imguiInitialized)
    {
        ImDrawData *drawData = ImGui::GetDrawData();
        if (drawData != nullptr && drawData->CmdListsCount > 0)
        {
            ImGui_ImplVulkan_RenderDrawData(drawData, commandBuffer);
        }
    }

    vkCmdEndRenderPass(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS)
    {
        throw std::runtime_error("Impossibile chiudere la registrazione del Command Buffer!");
    }
}

void WinINIT::updateCameraInput(float dt)
{
    if (!imguiInitialized)
        return;

    const ImGuiIO &io = ImGui::GetIO();
    if (io.WantCaptureKeyboard || !viewportHovered_)
        return;

    const auto &cam = engine3D.camera();
    const auto fwd = cam.forward();
    const auto flatFwd = mech::core::math::normalize(mech::core::math::Vec3{fwd.x, 0.0f, fwd.z});
    const auto right = mech::core::math::normalize(mech::core::math::cross(flatFwd, cam.worldUp));

    mech::core::math::Vec3 delta{0.0f, 0.0f, 0.0f};
    const float speed = 6.0f * dt;

    if (GetAsyncKeyState('W') & 0x8000)
        delta += flatFwd * speed;
    if (GetAsyncKeyState('S') & 0x8000)
        delta -= flatFwd * speed;
    if (GetAsyncKeyState('D') & 0x8000)
        delta += right * speed;
    if (GetAsyncKeyState('A') & 0x8000)
        delta -= right * speed;
    if (GetAsyncKeyState('E') & 0x8000)
        delta.y += speed;
    if (GetAsyncKeyState('Q') & 0x8000)
        delta.y -= speed;

    if (delta.x != 0.0f || delta.y != 0.0f || delta.z != 0.0f)
    {
        orbitTarget_ += delta;
        applyOrbitCamera();
    }
}

void WinINIT::drawFrame()
{
    if (framebufferResized)
    {
        framebufferResized = false;
        recreateSwapChain();
        return;
    }

    vkWaitForFences(device, 1, &inFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

    static auto lastTime = std::chrono::steady_clock::now();
    const auto now = std::chrono::steady_clock::now();
    const float dt = std::chrono::duration<float>(now - lastTime).count();
    lastTime = now;

    updateCameraInput(dt);
    engine3D.update(dt);

    if (auto *cube = engine3D.findItem(cubeMeshId_))
    {
        cube->transform.rotationDeg.y += dt * 45.0f;
    }

    currentFrameData = engine3D.buildFrameData();

    if (imguiInitialized)
    {
        ImGui_ImplVulkan_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        drawImGuiLayout();
        ImGui::Render();
    }

    uint32_t imageIndex = 0;
    VkResult acquireResult = vkAcquireNextImageKHR(
        device,
        swapChain,
        UINT64_MAX,
        imageAvailableSemaphores[currentFrame],
        VK_NULL_HANDLE,
        &imageIndex);
    if (acquireResult == VK_ERROR_OUT_OF_DATE_KHR)
    {
        recreateSwapChain();
        return;
    }
    if (acquireResult != VK_SUCCESS && acquireResult != VK_SUBOPTIMAL_KHR)
    {
        throw std::runtime_error("Impossibile acquisire l'immagine della Swapchain!");
    }

    vkResetFences(device, 1, &inFlightFences[currentFrame]);

    VkCommandBuffer cmd = commandBuffers[imageIndex];
    vkResetCommandBuffer(cmd, 0);
    recordCommandBuffer(cmd, imageIndex);

    VkSemaphore waitSemaphores[] = {imageAvailableSemaphores[currentFrame]};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    VkSemaphore signalSemaphores[] = {renderFinishedSemaphores[imageIndex]};

    VkSubmitInfo submitInfo{};
    submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    submitInfo.waitSemaphoreCount = 1;
    submitInfo.pWaitSemaphores = waitSemaphores;
    submitInfo.pWaitDstStageMask = waitStages;
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &cmd;
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = signalSemaphores;

    if (vkQueueSubmit(graphicsQueue, 1, &submitInfo, inFlightFences[currentFrame]) != VK_SUCCESS)
    {
        throw std::runtime_error("Impossibile inviare il Command Buffer alla coda grafica!");
    }

    VkPresentInfoKHR presentInfo{};
    presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
    presentInfo.waitSemaphoreCount = 1;
    presentInfo.pWaitSemaphores = signalSemaphores;

    VkSwapchainKHR swapChains[] = {swapChain};
    presentInfo.swapchainCount = 1;
    presentInfo.pSwapchains = swapChains;
    presentInfo.pImageIndices = &imageIndex;

    VkResult presentResult = vkQueuePresentKHR(graphicsQueue, &presentInfo);

    if (presentResult == VK_ERROR_OUT_OF_DATE_KHR || presentResult == VK_SUBOPTIMAL_KHR || framebufferResized)
    {
        framebufferResized = false;
        recreateSwapChain();
    }
    else if (presentResult != VK_SUCCESS)
    {
        throw std::runtime_error("Impossibile presentare l'immagine della Swapchain!");
    }

    currentFrame = (currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}

void WinINIT::cleanupSwapChain()
{
    if (device == VK_NULL_HANDLE)
    {
        return;
    }
    for (VkFramebuffer framebuffer : swapChainFramebuffers)
    {
        if (framebuffer != VK_NULL_HANDLE)
        {
            vkDestroyFramebuffer(device, framebuffer, nullptr);
        }
    }
    swapChainFramebuffers.clear();

    for (VkImageView imageView : swapChainImageViews)
    {
        if (imageView != VK_NULL_HANDLE)
        {
            vkDestroyImageView(device, imageView, nullptr);
        }
    }
    swapChainImageViews.clear();

    if (swapChain != VK_NULL_HANDLE)
    {
        vkDestroySwapchainKHR(device, swapChain, nullptr);
        swapChain = VK_NULL_HANDLE;
    }
}

void WinINIT::recreateSwapChain()
{
    RECT clientRect{};
    int clientWidth = 0;
    int clientHeight = 0;

    while (true)
    {
        if (windowHandle != nullptr && GetClientRect(windowHandle, &clientRect))
        {
            clientWidth = clientRect.right - clientRect.left;
            clientHeight = clientRect.bottom - clientRect.top;
        }

        if (clientWidth > 0 && clientHeight > 0)
        {
            break;
        }

        MSG msg{};
        bool quitReceived = false;
        while (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
            {
                PostQuitMessage(static_cast<int>(msg.wParam));
                quitReceived = true;
                break;
            }
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }

        if (quitReceived)
        {
            return;
        }

        Sleep(10);
    }

    width = clientWidth;
    height = clientHeight;

    vkDeviceWaitIdle(device);

    cleanupSwapChain();

    createSwapChain();
    createImageViews();
    createFramebuffers();

    releaseViewportImGuiTexture();
    viewportRt.resize(static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height));
    engine3D.setViewportSize(swapChainExtent.width, swapChainExtent.height);
    registerViewportImGuiTexture();

    if (renderFinishedSemaphores.size() != swapChainImages.size())
    {
        for (VkSemaphore semaphore : renderFinishedSemaphores)
        {
            if (semaphore != VK_NULL_HANDLE)
            {
                vkDestroySemaphore(device, semaphore, nullptr);
            }
        }
        renderFinishedSemaphores.resize(swapChainImages.size());

        VkSemaphoreCreateInfo semaphoreInfo{};
        semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

        for (size_t i = 0; i < renderFinishedSemaphores.size(); ++i)
        {
            if (vkCreateSemaphore(device, &semaphoreInfo, nullptr, &renderFinishedSemaphores[i]) != VK_SUCCESS)
            {
                throw std::runtime_error("Impossibile ricreare i semafori di render finished!");
            }
        }
    }
}

void WinINIT::destroySyncObjects()
{
    if (device == VK_NULL_HANDLE)
    {
        return;
    }

    for (VkFence fence : inFlightFences)
    {
        if (fence != VK_NULL_HANDLE)
        {
            vkDestroyFence(device, fence, nullptr);
        }
    }
    inFlightFences.clear();

    for (VkSemaphore semaphore : renderFinishedSemaphores)
    {
        if (semaphore != VK_NULL_HANDLE)
        {
            vkDestroySemaphore(device, semaphore, nullptr);
        }
    }
    renderFinishedSemaphores.clear();

    for (VkSemaphore semaphore : imageAvailableSemaphores)
    {
        if (semaphore != VK_NULL_HANDLE)
        {
            vkDestroySemaphore(device, semaphore, nullptr);
        }
    }
    imageAvailableSemaphores.clear();
}

//-------------------------------------------------------------------------------------------------------------------------
//------------------------------------------------- Scena 3d --------------------------------------------------------------
//-------------------------------------------------------------------------------------------------------------------------

void WinINIT::buildScene()
{
    applyOrbitCamera();
    using mech::core::RenderItem;
    using mech::core::math::Vec3;
    using mech::render::scene::Vertex3D;

    engine3D.clearItems();

    // Griglia stile Blender su Y = 0
    auto appendGridLines = [](std::vector<Vertex3D> &verts, float halfExtent, float minorStep, int majorEvery)
    {
        const int count = static_cast<int>(halfExtent / minorStep);
        const Vec3 minorCol{0.28f, 0.30f, 0.35f};
        const Vec3 majorCol{0.48f, 0.52f, 0.60f};
        const Vec3 axisXCol{0.85f, 0.25f, 0.25f};
        const Vec3 axisZCol{0.25f, 0.45f, 0.90f};
        const Vec3 up{0.0f, 1.0f, 0.0f};

        for (int i = -count; i <= count; ++i)
        {
            const float coord = static_cast<float>(i) * minorStep;
            const bool isMajor = (majorEvery > 0) && (i % majorEvery == 0);

            Vec3 colX = isMajor ? majorCol : minorCol;
            if (i == 0)
                colX = axisXCol;
            verts.push_back({{-halfExtent, 0.0f, coord}, up, colX});
            verts.push_back({{halfExtent, 0.0f, coord}, up, colX});

            Vec3 colZ = isMajor ? majorCol : minorCol;
            if (i == 0)
                colZ = axisZCol;
            verts.push_back({{coord, 0.0f, -halfExtent}, up, colZ});
            verts.push_back({{coord, 0.0f, halfExtent}, up, colZ});
        }
    };

    std::vector<Vertex3D> gridVerts;
    appendGridLines(gridVerts, 16.0f, 1.0f, 4);
    gridMeshId_ = pipeline3D.uploadLines(gridVerts);
    if (gridMeshId_ != 0)
    {
        RenderItem gridItem{};
        gridItem.meshId = gridMeshId_;
        engine3D.submitItem(gridItem);
    }

    const std::vector<Vertex3D> cubeVerts = {
        {{-0.5f, -0.5f, 0.5f}, {0, 0, 1}, {0.90f, 0.30f, 0.25f}},
        {{0.5f, -0.5f, 0.5f}, {0, 0, 1}, {0.90f, 0.30f, 0.25f}},
        {{0.5f, 0.5f, 0.5f}, {0, 0, 1}, {0.90f, 0.30f, 0.25f}},
        {{-0.5f, 0.5f, 0.5f}, {0, 0, 1}, {0.90f, 0.30f, 0.25f}},

        {{0.5f, -0.5f, -0.5f}, {0, 0, -1}, {0.25f, 0.65f, 0.90f}},
        {{-0.5f, -0.5f, -0.5f}, {0, 0, -1}, {0.25f, 0.65f, 0.90f}},
        {{-0.5f, 0.5f, -0.5f}, {0, 0, -1}, {0.25f, 0.65f, 0.90f}},
        {{0.5f, 0.5f, -0.5f}, {0, 0, -1}, {0.25f, 0.65f, 0.90f}},

        {{0.5f, -0.5f, 0.5f}, {1, 0, 0}, {0.30f, 0.85f, 0.45f}},
        {{0.5f, -0.5f, -0.5f}, {1, 0, 0}, {0.30f, 0.85f, 0.45f}},
        {{0.5f, 0.5f, -0.5f}, {1, 0, 0}, {0.30f, 0.85f, 0.45f}},
        {{0.5f, 0.5f, 0.5f}, {1, 0, 0}, {0.30f, 0.85f, 0.45f}},

        {{-0.5f, -0.5f, -0.5f}, {-1, 0, 0}, {0.95f, 0.75f, 0.20f}},
        {{-0.5f, -0.5f, 0.5f}, {-1, 0, 0}, {0.95f, 0.75f, 0.20f}},
        {{-0.5f, 0.5f, 0.5f}, {-1, 0, 0}, {0.95f, 0.75f, 0.20f}},
        {{-0.5f, 0.5f, -0.5f}, {-1, 0, 0}, {0.95f, 0.75f, 0.20f}},

        {{-0.5f, 0.5f, 0.5f}, {0, 1, 0}, {0.85f, 0.85f, 0.92f}},
        {{0.5f, 0.5f, 0.5f}, {0, 1, 0}, {0.85f, 0.85f, 0.92f}},
        {{0.5f, 0.5f, -0.5f}, {0, 1, 0}, {0.85f, 0.85f, 0.92f}},
        {{-0.5f, 0.5f, -0.5f}, {0, 1, 0}, {0.85f, 0.85f, 0.92f}},

        {{-0.5f, -0.5f, -0.5f}, {0, -1, 0}, {0.45f, 0.45f, 0.50f}},
        {{0.5f, -0.5f, -0.5f}, {0, -1, 0}, {0.45f, 0.45f, 0.50f}},
        {{0.5f, -0.5f, 0.5f}, {0, -1, 0}, {0.45f, 0.45f, 0.50f}},
        {{-0.5f, -0.5f, 0.5f}, {0, -1, 0}, {0.45f, 0.45f, 0.50f}},
    };

    std::vector<std::uint32_t> cubeIndices;
    cubeIndices.reserve(36);
    for (std::uint32_t face = 0; face < 6; ++face)
    {
        const std::uint32_t base = face * 4;
        cubeIndices.push_back(base + 0);
        cubeIndices.push_back(base + 1);
        cubeIndices.push_back(base + 2);
        cubeIndices.push_back(base + 0);
        cubeIndices.push_back(base + 2);
        cubeIndices.push_back(base + 3);
    }

    cubeMeshId_ = pipeline3D.uploadMesh(cubeVerts, cubeIndices);
    if (cubeMeshId_ != 0)
    {
        RenderItem cubeItem{};
        cubeItem.meshId = cubeMeshId_;
        cubeItem.transform.position = {0.0f, 1.0f, 0.0f};
        cubeItem.transform.scale = {1.5f, 1.5f, 1.5f};
        engine3D.submitItem(cubeItem);
    }
}

void WinINIT::applyOrbitCamera()
{
    orbitPitchDeg_ = std::clamp(orbitPitchDeg_, -85.0f, 85.0f);
    orbitDistance_ = std::clamp(orbitDistance_, 1.5f, 80.0f);

    const float yaw   = mech::core::math::radians(orbitYawDeg_);
    const float pitch = mech::core::math::radians(orbitPitchDeg_);
    const float cosP  = std::cos(pitch);

    const mech::core::math::Vec3 offset{
        orbitDistance_ * cosP * std::cos(yaw),
        orbitDistance_ * std::sin(pitch),
        orbitDistance_ * cosP * std::sin(yaw)
    };

    auto &cam = engine3D.camera();
    cam.position = orbitTarget_ + offset;
    cam.worldUp  = {0.0f, 1.0f, 0.0f};

    const mech::core::math::Vec3 toTarget = mech::core::math::normalize(orbitTarget_ - cam.position);
    cam.yawDeg   = mech::core::math::degrees(std::atan2(toTarget.z, toTarget.x));
    cam.pitchDeg = mech::core::math::degrees(std::asin(std::clamp(toTarget.y, -1.0f, 1.0f)));
}