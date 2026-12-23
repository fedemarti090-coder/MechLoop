#pragma once

#include "math/basicMath.hpp"
#include <cstdint>
#include <vector>

namespace mech::core
{
   struct EngineConfig
    {
        float fovYDeg = 39.6f;
        float zNear = 0.2f;
        float zFar = 500.0f;
        float moveSpeed = 6.0f;
        float mouseSensitivity = 0.15f;
    };

    struct EngineParams
    {
        bool wireframe = false;
        bool paused = false;
        float timeScale = 1.0f;
        math::Vec3 lightDir = math::normalize(math::Vec3{-0.4f, -0.8f, -0.45f});
        math::Vec3 clearColor{0.04f, 0.04f, 0.05f};
    };

    struct CameraState
    {
        math::Vec3 position{0.0f, 1.5f, 6.0f};
        float yawDeg = -90.0f;
        float pitchDeg = -10.0f;
        math::Vec3 worldUp{0.0f, 1.0f, 0.0f};

        math::Vec3 forward() const noexcept;
        math::Mat4 viewMatrix() const noexcept;
    };

    struct Transform
    {
        math::Vec3 position{0.0f, 0.0f, 0.0f};
        math::Vec3 rotationDeg{0.0f, 0.0f, 0.0f};
        math::Vec3 scale{1.0f, 1.0f, 1.0f};

        math::Mat4 modelMatrix() const noexcept;
    };

    struct RenderItem
    {
        std::uint32_t meshId = 0;
        std::uint32_t materialId = 0;
        Transform transform{};
    };

    struct FrameData
    {
        float deltaTime = 0.0f;
        float elapsedTime = 0.0f;
        float aspectRatio = 16.0f / 9.0f;
        math::Vec3 orbitTarget{0.0f, 0.0f, 0.0f};
        bool useOrbitTarget = false;
        math::Mat4 view = math::Mat4::identity();
        math::Mat4 proj = math::Mat4::identity();
        math::Mat4 viewProj = math::Mat4::identity();
        EngineParams params{};
        std::vector<RenderItem> drawList;
    };

    class Engine3D
    {
    private:
        EngineConfig config_{};
        EngineParams params_{};
        CameraState camera_{};

        math::Vec3 orbitTarget_{0.0f, 0.0f, 0.0f};
        bool useOrbitTarget_ = false;

        std::uint32_t viewportWidth_ = 1280;
        std::uint32_t viewportHeight_ = 720;
        float elapsedTime_ = 0.0f;
        float lastDeltaTime_ = 0.0f;
        bool initialized_ = false;

        std::vector<RenderItem> items_;

    public:
        Engine3D() = default;
        ~Engine3D() = default;

        bool init(const EngineConfig &config = {});
        void shutdown();

        void update(float rawDeltaSec);
        void setViewportSize(std::uint32_t width, std::uint32_t height);

        void moveCamera(math::Vec3 localInput, float dt);
        void rotateCamera(float deltaYawDeg, float deltaPitchDeg);

        void setOrbitTarget(math::Vec3 target, bool enabled = true) noexcept
        {
            orbitTarget_ = target;
            useOrbitTarget_ = enabled;
        }

        std::uint32_t submitItem(const RenderItem &item);
        void clearItems();

        FrameData buildFrameData();

        EngineParams &params() noexcept { return params_; }
        const EngineParams &params() const noexcept { return params_; }
        CameraState &camera() noexcept { return camera_; }
        const CameraState &camera() const noexcept { return camera_; }

        RenderItem *findItem(std::uint32_t meshId) noexcept;
    };
} // namespace mech::core