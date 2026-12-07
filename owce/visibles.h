
#pragma once
#include <cstdint>
#include "math_types.h"

using VisibleId = uint32_t;
constexpr VisibleId INVALID_VISIBLE = 0;

namespace Visibles {
    void Init();
    void Shutdown();
    VisibleId Create(const char* modelPath, const char* animPath = nullptr, float modelScale = 1.0f, Vec3f rotation = { 0.0f, 0.0f, 0.0f }, bool rootMotion = true);
    
    void Destroy(VisibleId id);

    // Sets the visible's world yaw in radians.
    void SetYaw(VisibleId id, float yawRadians);

    // Game code calls this when switching clips (e.g. idle -> walk)
    void SetAnim(VisibleId id, int animIndex, float speed = 1.0f, bool loop = true);

    // Engine calls this once per frame; handles frame stepping and looping
    void Update(float dt);

    // Engine calls this inside BeginMode3D
    void Draw(VisibleId id, float x, float y, float z, float scale = 1.0f);
}


