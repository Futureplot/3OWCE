#pragma once
#include "engine.h"
#include <raylib.h>
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Collision/ObjectLayer.h>
namespace Physics {
    bool Init();
    void Shutdown();
    void Step(float fixedDt);
    JPH::BodyInterface& GetBodyInterface();


    JPH::BodyID CreateBoxBody(Vec3f pos, Vec3f halfExtents, bool isDynamic);
    JPH::BodyID CreateStaticMeshBody(const Model& model, Vec3f pos, float scale);
    void DestroyBody(JPH::BodyID id);

    Vec3f GetBodyPosition(JPH::BodyID id);
    void GetBodyTransformMatrix(JPH::BodyID id, float outMat16[16]);
    void SetHorizontalVelocity(JPH::BodyID id, float vx, float vz);
    void AddImpulse(JPH::BodyID id, Vec3f impulse);
    void SetBodyYaw(JPH::BodyID id, float yawRadians);
    float GetBodyYaw(JPH::BodyID id);

    namespace Layers {
    static constexpr JPH::ObjectLayer NON_MOVING = 0;
    static constexpr JPH::ObjectLayer MOVING     = 1;
    static constexpr JPH::ObjectLayer NUM_LAYERS = 2;
}

}