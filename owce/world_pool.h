#pragma once
#include "engine.h"
#include "visibles.h"
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>

constexpr uint32_t MAX_ENTITIES = 4096;

struct EntitySlot {
    bool active = false;
    JPH::BodyID bodyId;
    Vec3f halfExtents;
    ColorRGBA color;
    VisibleId visibleId = INVALID_VISIBLE;
    
    float visualScale = 1.0f;
    float visualYOffset = 0.0f;
    float visualRotationXDegrees = 0.0f;
};

namespace WorldPool {
    void Clear();
    EntityID Allocate(JPH::BodyID bodyId, Vec3f halfExtents, ColorRGBA color);
    void Free(EntityID id);
    EntitySlot* Get(EntityID id);
    EntitySlot* GetRawArray();
}