#include "3DEngine.hpp"

#include <algorithm>
#include <cmath>

namespace mech::core
{
    math::Vec3 CameraState::forward() const noexcept
    {
        const float yaw = math::radians(yawDeg);
        const float pitch = math::radians(pitchDeg);

        math::Vec3 dir{
            std::cos(yaw) * std::cos(pitch),
            std::sin(pitch),
            std::sin(yaw) * std::cos(pitch)};
        return math::normalize(dir);
    }

    math::Mat4 CameraState::viewMatrix() const noexcept
    {
        const math::Vec3 fwd = forward();
        return math::lookAt(position, position + fwd, worldUp);
    }

    math::Mat4 Transform::modelMatrix() const noexcept
    {
        const math::Mat4 t = math::translate(position);
        const math::Mat4 rz = math::rotateZ(math::radians(rotationDeg.z));
        const math::Mat4 ry = math::rotateY(math::radians(rotationDeg.y));
        const math::Mat4 rx = math::rotateX(math::radians(rotationDeg.x));
        const math::Mat4 s = math::scale(scale);
        return t * (ry * rx * rz) * s;
    }

    bool Engine3D::init(const EngineConfig &config)
    {
        config_ = config;
        params_ = EngineParams{};
        camera_ = CameraState{};
        items_.clear();
        elapsedTime_ = 0.0f;
        lastDeltaTime_ = 0.0f;
        initialized_ = true;
        return true;
    }

    void Engine3D::shutdown()
    {
        items_.clear();
        initialized_ = false;
    }

    void Engine3D::update(float rawDeltaSec)
    {
        if (!initialized_)
        {
            return;
        }

        const float clampedDt = std::clamp(rawDeltaSec, 0.0f, 0.1f);
        lastDeltaTime_ = clampedDt;

        if (!params_.paused)
        {
            elapsedTime_ += clampedDt * std::max(0.0f, params_.timeScale);
        }
    }

    void Engine3D::setViewportSize(std::uint32_t width, std::uint32_t height)
    {
        viewportWidth_ = std::max<std::uint32_t>(1, width);
        viewportHeight_ = std::max<std::uint32_t>(1, height);
    }

    void Engine3D::moveCamera(math::Vec3 localInput, float dt)
    {
        const math::Vec3 fwd = camera_.forward();
        const math::Vec3 flatFwd = math::normalize(math::Vec3{fwd.x, 0.0f, fwd.z});
        const math::Vec3 right = math::normalize(math::cross(flatFwd, camera_.worldUp));

        const float speed = config_.moveSpeed * dt;
        camera_.position += flatFwd * (localInput.z * speed);
        camera_.position += right * (localInput.x * speed);
        camera_.position.y += localInput.y * speed;
    }

    void Engine3D::rotateCamera(float deltaYawDeg, float deltaPitchDeg)
    {
        camera_.yawDeg += deltaYawDeg * config_.mouseSensitivity;
        camera_.pitchDeg = std::clamp(
            camera_.pitchDeg + deltaPitchDeg * config_.mouseSensitivity,
            -89.0f,
            89.0f);
    }

    std::uint32_t Engine3D::submitItem(const RenderItem &item)
    {
        items_.push_back(item);
        return static_cast<std::uint32_t>(items_.size() - 1);
    }

    void Engine3D::clearItems()
    {
        items_.clear();
    }

    FrameData Engine3D::buildFrameData()
    {
        FrameData frame{};
        frame.deltaTime = lastDeltaTime_;
        frame.elapsedTime = elapsedTime_;
        frame.aspectRatio = static_cast<float>(viewportWidth_) / static_cast<float>(viewportHeight_);
        frame.useOrbitTarget = useOrbitTarget_;
        frame.orbitTarget = orbitTarget_;

        frame.view = useOrbitTarget_
                         ? math::lookAt(camera_.position, orbitTarget_, camera_.worldUp)
                         : camera_.viewMatrix();
        frame.proj = math::perspectiveVulkan(
            math::radians(config_.fovYDeg),
            frame.aspectRatio,
            config_.zNear,
            config_.zFar);
        frame.viewProj = frame.proj * frame.view;
        frame.params = params_;
        frame.drawList = items_;
        return frame;
    }

    RenderItem *Engine3D::findItem(std::uint32_t meshId) noexcept
    {
        for (RenderItem &item : items_)
        {
            if (item.meshId == meshId)
            {
                return &item;
            }
        }
        return nullptr;
    }
} // namespace mech::core
