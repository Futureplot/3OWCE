#pragma once
#include "engine.h"

struct PlayerConfig {
    Vec3f spawnPos{ 0.0f, 1.2f, 2.0f };
    Vec3f halfExtents{ 0.6f, 0.6f, 0.6f };
    ColorRGBA color{ 50, 180, 230, 255 };
    float moveSpeed = 8.0f;
    Vec3f camOffset{ 0.0f, 10.0f, 12.0f };
    float camLookHeight = 0.5f;
};

namespace Player {
    void Spawn(const PlayerConfig& cfg);
    void Update(float fixedDt);
    void Despawn();

    bool IsValid();
    EntityID GetEntity();
    Vec3f GetPosition();
}