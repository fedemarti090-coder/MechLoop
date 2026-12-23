#include "VulkanRender.hpp"

#include <iterator>
#include <stdexcept>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

bool WinINIT::forwardImGuiWndProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
    return ImGui_ImplWin32_WndProcHandler(hwnd, uMsg, wParam, lParam) != 0;
}

void WinINIT::initImGui()
{
    VkDescriptorPoolSize poolSizes[] = {
        {VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER, 64},
        {VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE, 32},
        {VK_DESCRIPTOR_TYPE_SAMPLER, 32},
    };

    VkDescriptorPoolCreateInfo poolInfo{};
    poolInfo.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    poolInfo.flags = VK_DESCRIPTOR_POOL_CREATE_FREE_DESCRIPTOR_SET_BIT;
    poolInfo.maxSets = 128;
    poolInfo.poolSizeCount = static_cast<uint32_t>(std::size(poolSizes));
    poolInfo.pPoolSizes = poolSizes;

    if (vkCreateDescriptorPool(device, &poolInfo, nullptr, &imguiDescriptorPool) != VK_SUCCESS)
    {
        throw std::runtime_error("[VULKAN] Impossibile creare il Descriptor Pool per ImGui!");
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGuiIO &io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;
    io.ConfigFlags &= ~ImGuiConfigFlags_ViewportsEnable;

    ImGui::StyleColorsDark();

    if (!ImGui_ImplWin32_Init(windowHandle))
    {
        ImGui::DestroyContext();
        vkDestroyDescriptorPool(device, imguiDescriptorPool, nullptr);
        imguiDescriptorPool = VK_NULL_HANDLE;
        throw std::runtime_error("[IMGUI] ImGui_ImplWin32_Init fallita!");
    }

    ImGui_ImplVulkan_InitInfo initInfo{};
    initInfo.ApiVersion = VK_API_VERSION_1_3;
    initInfo.Instance = instance;
    initInfo.PhysicalDevice = physicalDevice;
    initInfo.Device = device;
    initInfo.QueueFamily = graphicsQueueFamilyIndex;
    initInfo.Queue = graphicsQueue;
    initInfo.DescriptorPool = imguiDescriptorPool;
    initInfo.MinImageCount = static_cast<uint32_t>(swapChainImages.size());
    initInfo.ImageCount = static_cast<uint32_t>(swapChainImages.size());
    initInfo.PipelineInfoMain.RenderPass = renderPass;
    initInfo.PipelineInfoMain.Subpass = 0;
    initInfo.PipelineInfoMain.MSAASamples = VK_SAMPLE_COUNT_1_BIT;

    if (!ImGui_ImplVulkan_Init(&initInfo))
    {
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        vkDestroyDescriptorPool(device, imguiDescriptorPool, nullptr);
        imguiDescriptorPool = VK_NULL_HANDLE;
        throw std::runtime_error("[IMGUI] ImGui_ImplVulkan_Init fallita!");
    }

    imguiInitialized = true;
}

void WinINIT::cleanupImGui()
{
    if (!imguiInitialized && imguiDescriptorPool == VK_NULL_HANDLE)
    {
        return;
    }

    if (device != VK_NULL_HANDLE)
    {
        vkDeviceWaitIdle(device);
    }

    if (imguiInitialized)
    {
        ImGui_ImplVulkan_Shutdown();
        ImGui_ImplWin32_Shutdown();
        ImGui::DestroyContext();
        imguiInitialized = false;
    }

    if (imguiDescriptorPool != VK_NULL_HANDLE && device != VK_NULL_HANDLE)
    {
        vkDestroyDescriptorPool(device, imguiDescriptorPool, nullptr);
        imguiDescriptorPool = VK_NULL_HANDLE;
    }
}

void WinINIT::onImGuiSwapChainRecreated()
{
    if (!imguiInitialized || swapChainImages.empty())
    {
        return;
    }

    const uint32_t count = static_cast<uint32_t>(swapChainImages.size());
    ImGui_ImplVulkan_SetMinImageCount(count);
}

void WinINIT::drawImGuiLayout()
{
    ImGui::DockSpaceOverViewport(0, ImGui::GetMainViewport(), ImGuiDockNodeFlags_PassthruCentralNode);

    ImGui::Begin("Viewport 3D");
    const ImVec2 avail = ImGui::GetContentRegionAvail();
    void *tex = viewportRt.imguiTextureId();
    if (tex != nullptr && avail.x > 1.0f && avail.y > 1.0f)
    {
        engine3D.setViewportSize(
            static_cast<std::uint32_t>(avail.x),
            static_cast<std::uint32_t>(avail.y));
        ImGui::Image(reinterpret_cast<ImTextureID>(tex), avail);
        viewportHovered_ = cameraDragging_ || ImGui::IsItemHovered() || ImGui::IsWindowHovered(ImGuiHoveredFlags_AllowWhenBlockedByActiveItem);
    }
    else
    {
        viewportHovered_ = false;
        ImGui::Text("In attesa del VkImage offscreen");
    }
    ImGui::End();

    ImGui::Begin("Controller Editor");
    ImGui::Text("controller.cpp (hot-reload DLL/SO - Fase 5)");
    ImGui::End();

    ImGui::Begin("Inspector / Plant");
    ImGui::Text("Sensori / Attuatori / Fault injection");
    ImGui::End();

    ImGui::Begin("Console");
    ImGui::Text("Build log & diagnostica");
    ImGui::End();
}

void WinINIT::registerViewportImGuiTexture()
{
    if (!imguiInitialized)
    {
        return;
    }

    releaseViewportImGuiTexture();

    if (viewportRt.colorImageView() == VK_NULL_HANDLE || viewportRt.sampler() == VK_NULL_HANDLE)
    {
        return;
    }

    VkDescriptorSet set = ImGui_ImplVulkan_AddTexture(
        viewportRt.sampler(),
        viewportRt.colorImageView(),
        VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);

    viewportRt.setImGuiTextureId(set);
}

void WinINIT::releaseViewportImGuiTexture()
{
    void *rawTex = viewportRt.imguiTextureId();
    if (rawTex == nullptr)
    {
        return;
    }

    if (device != VK_NULL_HANDLE)
    {
        vkDeviceWaitIdle(device);
    }

    if (imguiInitialized)
    {
        ImGui_ImplVulkan_RemoveTexture(static_cast<VkDescriptorSet>(rawTex));
    }

    viewportRt.setImGuiTextureId(nullptr);
}