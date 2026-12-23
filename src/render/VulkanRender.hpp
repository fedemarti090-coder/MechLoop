#ifndef UNICODE
#define UNICODE
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#ifndef VK_USE_PLATFORM_WIN32_KHR
#define VK_USE_PLATFORM_WIN32_KHR
#endif

#include <windows.h>
#include <vulkan/vulkan.h>
#include <vector>
#include <chrono>

// ImGui
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_vulkan.h"

// Motore 3D
#include "scene/viewportRt.hpp"
#include "scene/pipeline3D.hpp"
#include "../core/3DEngine.hpp"

class WinINIT
{
private:
    // Fase 0

    struct SwapChainSupportDetails
    {
        VkSurfaceCapabilitiesKHR capabilities;
        std::vector<VkSurfaceFormatKHR> formats;
        std::vector<VkPresentModeKHR> presentModes;
    };

    VkInstance instance = VK_NULL_HANDLE;
    VkSurfaceKHR surface = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice = VK_NULL_HANDLE;
    VkDevice device = VK_NULL_HANDLE;
    VkQueue graphicsQueue = VK_NULL_HANDLE;

    VkSwapchainKHR swapChain = VK_NULL_HANDLE;
    std::vector<VkImage> swapChainImages;
    VkFormat swapChainImageFormat = VK_FORMAT_B8G8R8A8_SRGB;
    VkExtent2D swapChainExtent;

    int width = 1200;
    int height = 800;

    uint32_t findGraphicsQueueFamily(VkPhysicalDevice device);
    SwapChainSupportDetails querySwapChainSupport(VkPhysicalDevice device);
    VkSurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<VkSurfaceFormatKHR> &availableFormats);
    VkPresentModeKHR chooseSwapPresentMode(const std::vector<VkPresentModeKHR> &availablePresentModes);
    VkExtent2D chooseSwapExtent(const VkSurfaceCapabilitiesKHR &capabilities);
    void createSwapChain();

    uint32_t graphicsQueueFamilyIndex = 0;
    VkCommandPool commandPool = VK_NULL_HANDLE;
    void createCommandPool();

    std::vector<VkCommandBuffer> commandBuffers;
    void createCommandBuffers();

    VkRenderPass renderPass = VK_NULL_HANDLE;
    void createRenderPass();

    std::vector<VkImageView> swapChainImageViews;
    std::vector<VkFramebuffer> swapChainFramebuffers;
    void createImageViews();
    void createFramebuffers();

    static constexpr int MAX_FRAMES_IN_FLIGHT = 2;

    std::vector<VkSemaphore> imageAvailableSemaphores;
    std::vector<VkSemaphore> renderFinishedSemaphores;
    std::vector<VkFence> inFlightFences;
    size_t currentFrame = 0;
    void createSyncObjects();

    int rateDeviceSuitability(VkPhysicalDevice device);
    bool checkDeviceExtensionSupport(VkPhysicalDevice device);
    VkPhysicalDevice pickPhysicalDevice(const std::vector<VkPhysicalDevice> &devices);

    void initVulkan(HWND hwnd, HINSTANCE hInstance);
    void cleanupVulkan();

    // Fase 1

    void logSelectedGPU(VkPhysicalDevice device, int score);
    void recordCommandBuffer(VkCommandBuffer commandBuffer, uint32_t imageIndex);
    void drawFrame();

    bool framebufferResized = false;
    HWND windowHandle = nullptr;
    void cleanupSwapChain();
    void recreateSwapChain();

    void destroySyncObjects();

    // Fase 2

    VkDescriptorPool imguiDescriptorPool = VK_NULL_HANDLE;
    bool imguiInitialized = false;

    void initImGui();
    void cleanupImGui();
    void drawImGuiLayout();
    void onImGuiSwapChainRecreated();

    static bool forwardImGuiWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);

    void registerViewportImGuiTexture();
    void releaseViewportImGuiTexture();

    // Fase 3
    mech::core::Engine3D engine3D;
    mech::core::FrameData currentFrameData;
    mech::render::scene::ViewportRt viewportRt;
    mech::render::scene::Pipeline3D pipeline3D;

    // Fase 3 -> Scene
    std::uint32_t cubeMeshId_ = 0;
    std::uint32_t floorMeshId_ = 0;
    std::uint32_t gridMeshId_ = 0;
    void buildScene();

    bool cameraDragging_ = false;
    bool panning_ = false;
    POINT lastMousePos_{};
    bool viewportHovered_ = false;

    // OrbitControls
    mech::core::math::Vec3 orbitTarget_{0.0f, 1.0f, 0.0f};
    float sphericalRadius_ = 16.5f;
    float sphericalPhi_    = 0.98f;
    float sphericalTheta_  = 0.68f;

    float sphericalDeltaPhi_   = 0.0f;
    float sphericalDeltaTheta_ = 0.0f;
    float zoomScale_           = 1.0f;
    bool  enableDamping_       = true;
    float dampingFactor_       = 0.22f;

    void applyOrbitCamera();
    void updateOrbitControls(float dt);

public:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
    int Run(HINSTANCE hInstance, int nCmdShow);
};