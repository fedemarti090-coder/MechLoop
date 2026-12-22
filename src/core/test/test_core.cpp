#include "../3DEngine.hpp"

#include <cassert>
#include <cmath>
#include <iostream>

namespace
{

    bool approxEq(float a, float b, float eps = 1e-4f)
    {
        return std::fabs(a - b) <= eps;
    }

    bool isFiniteMat4(const mech::core::math::Mat4 &m)
    {
        for (float v : m.m)
        {
            if (!std::isfinite(v))
            {
                return false;
            }
        }
        return true;
    }

} // namespace

int main()
{
    using namespace mech::core;
    using namespace mech::core::math;

    Engine3D engine;
    EngineConfig cfg{};
    cfg.fovYDeg = 60.0f;
    cfg.zNear = 0.1f;
    cfg.zFar = 500.0f;
    cfg.moveSpeed = 10.0f;
    cfg.mouseSensitivity = 0.5f;

    assert(engine.init(cfg));
    engine.setViewportSize(1920, 1080);

    // 1. Update base + clamp dt grande
    engine.update(0.5f);
    FrameData f1 = engine.buildFrameData();
    assert(approxEq(f1.deltaTime, 0.1f));
    assert(approxEq(f1.elapsedTime, 0.1f));
    assert(approxEq(f1.aspectRatio, 1920.0f / 1080.0f));
    assert(isFiniteMat4(f1.view));
    assert(isFiniteMat4(f1.proj));
    assert(isFiniteMat4(f1.viewProj));

    // 2. Pausa e timeScale
    engine.params().paused = true;
    engine.update(1.0f);
    FrameData f2 = engine.buildFrameData();
    assert(approxEq(f2.elapsedTime, f1.elapsedTime));

    engine.params().paused = false;
    engine.params().timeScale = 2.0f;
    engine.update(0.05f);
    FrameData f3 = engine.buildFrameData();
    assert(approxEq(f3.elapsedTime, f1.elapsedTime + 0.1f));

    // 3. Camera: movimento + rotazione con clamp pitch
    const Vec3 startPos = engine.camera().position;
    engine.moveCamera(Vec3{0.0f, 0.0f, 1.0f}, 1.0f);
    assert(length(engine.camera().position - startPos) > 0.1f);

    engine.rotateCamera(20.0f, -500.0f);
    assert(engine.camera().pitchDeg >= -89.0f && engine.camera().pitchDeg <= 89.0f);

    // 4. Submit oggetti e trasformazioni
    Transform t{};
    t.position = Vec3{2.0f, 0.0f, -4.0f};
    t.rotationDeg = Vec3{0.0f, 45.0f, 0.0f};
    t.scale = Vec3{1.0f, 2.0f, 1.0f};
    const Mat4 model = t.modelMatrix();
    assert(isFiniteMat4(model));

    const std::uint32_t id0 = engine.submitItem(RenderItem{1, 0, t});
    const std::uint32_t id1 = engine.submitItem(RenderItem{2, 1, Transform{}});
    assert(id0 == 0 && id1 == 1);

    FrameData f4 = engine.buildFrameData();
    assert(f4.drawList.size() == 2);
    assert(f4.drawList[0].meshId == 1);

    engine.clearItems();
    assert(engine.buildFrameData().drawList.empty());

    // 5. Log di controllo visivo
    std::cout << "OK | elapsed=" << f4.elapsedTime
              << " | aspect=" << f4.aspectRatio
              << " | camPos=(" << engine.camera().position.x << ", "
              << engine.camera().position.y << ", "
              << engine.camera().position.z << ")"
              << " | viewProj[15]=" << f4.viewProj.m[15] << "\n";

    engine.shutdown();
    return 0;
}

/*

per testare il motore grafico 3d

g++ -std=c++20 -O2 -Wall -Wextra -I.. ..\3DEngine.cpp test_core.cpp -o build\test_core.exe
.\build\test_core.exe
*/