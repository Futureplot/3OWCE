
#pragma once
#include "engine.h"

namespace Vehicle {
    void Spawn(Vec3f pos);
    void Update(float fixedDt, bool controlled);
    Vec3f GetPosition();
    float GetYaw();
    void Despawn();
}