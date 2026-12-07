#include "world_pool.h"

namespace {
    EntitySlot sPool[MAX_ENTITIES];
}

void WorldPool::Clear() {
    for (uint32_t i = 0; i < MAX_ENTITIES; ++i) {
        sPool[i].active = false;
        sPool[i].bodyId = JPH::BodyID();
        sPool[i].visibleId = INVALID_VISIBLE;
        sPool[i].visualScale = 1.0f;
        sPool[i].visualYOffset = 0.0f;
        sPool[i].visualRotationXDegrees = 0.0f;
    }
}

EntityID WorldPool::Allocate(JPH::BodyID bodyId, Vec3f halfExtents, ColorRGBA color) {
    // Slot 0 is reserved as INVALID_ENTITY
    for (uint32_t i = 1; i < MAX_ENTITIES; ++i) {
        if (!sPool[i].active) {
            sPool[i].active = true;
            sPool[i].bodyId = bodyId;
            sPool[i].halfExtents = halfExtents;
            sPool[i].color = color;
            sPool[i].visibleId = INVALID_VISIBLE;
            sPool[i].visualScale = 1.0f;
            sPool[i].visualYOffset = 0.0f;
            sPool[i].visualRotationXDegrees = 0.0f;
            return i;
        }
    }
    return INVALID_ENTITY;
}

void WorldPool::Free(EntityID id) {
    if (id == INVALID_ENTITY || id >= MAX_ENTITIES) return;
    sPool[id].active = false;
    sPool[id].bodyId = JPH::BodyID();
    sPool[id].visibleId = INVALID_VISIBLE;
    sPool[id].visualScale = 1.0f;
    sPool[id].visualYOffset = 0.0f;
    sPool[id].visualRotationXDegrees = 0.0f;
}

EntitySlot* WorldPool::Get(EntityID id) {
    if (id == INVALID_ENTITY || id >= MAX_ENTITIES || !sPool[id].active) {
        return nullptr;
    }
    return &sPool[id];
}

EntitySlot* WorldPool::GetRawArray() {
    return sPool;
}