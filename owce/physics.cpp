#include "physics.h"
#include "physics_shapes.h"

#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/Factory.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <cmath>
#include <thread>

JPH_SUPPRESS_WARNINGS
using namespace JPH;

namespace Layers {
    static constexpr ObjectLayer NON_MOVING = 0;
    static constexpr ObjectLayer MOVING     = 1;
    static constexpr ObjectLayer NUM_LAYERS = 2;
}

namespace BroadPhaseLayers {
    static constexpr BroadPhaseLayer NON_MOVING(0);
    static constexpr BroadPhaseLayer MOVING(1);
    static constexpr uint NUM_LAYERS = 2;
}

class BPLayerInterfaceImpl final : public BroadPhaseLayerInterface {
public:
    BPLayerInterfaceImpl() {
        mMap[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
        mMap[Layers::MOVING]     = BroadPhaseLayers::MOVING;
    }
    uint GetNumBroadPhaseLayers() const override { return BroadPhaseLayers::NUM_LAYERS; }
    BroadPhaseLayer GetBroadPhaseLayer(ObjectLayer layer) const override { return mMap[layer]; }
#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
    const char* GetBroadPhaseLayerName(BroadPhaseLayer layer) const override {
        return ((BroadPhaseLayer::Type)layer == 0) ? "NON_MOVING" : "MOVING";
    }
#endif
private:
    BroadPhaseLayer mMap[Layers::NUM_LAYERS];
};

class ObjectVsBroadPhaseFilterImpl final : public ObjectVsBroadPhaseLayerFilter {
public:
    bool ShouldCollide(ObjectLayer l1, BroadPhaseLayer l2) const override {
        return (l1 == Layers::NON_MOVING) ? (l2 == BroadPhaseLayers::MOVING) : true;
    }
};

class ObjectLayerPairFilterImpl final : public ObjectLayerPairFilter {
public:
    bool ShouldCollide(ObjectLayer o1, ObjectLayer o2) const override {
        return (o1 == Layers::NON_MOVING) ? (o2 == Layers::MOVING) : true;
    }
};

namespace {
    TempAllocatorImpl* sTempAllocator = nullptr;
    JobSystemThreadPool* sJobSystem = nullptr;
    PhysicsSystem* sPhysicsSystem = nullptr;

    BPLayerInterfaceImpl sBPLayerInterface;
    ObjectVsBroadPhaseFilterImpl sObjVsBPFilter;
    ObjectLayerPairFilterImpl sObjPairFilter;
}

bool Physics::Init() {
    RegisterDefaultAllocator();
    Factory::sInstance = new Factory();
    RegisterTypes();

    sTempAllocator = new TempAllocatorImpl(10 * 1024 * 1024);

    int threads = (int)std::thread::hardware_concurrency() - 1;
    if (threads < 1) threads = 1;
    sJobSystem = new JobSystemThreadPool(cMaxPhysicsJobs, cMaxPhysicsBarriers, threads);

    sPhysicsSystem = new PhysicsSystem();
    sPhysicsSystem->Init(65536, 0, 65536, 10240, sBPLayerInterface, sObjVsBPFilter, sObjPairFilter);
    sPhysicsSystem->SetGravity(Vec3(0.0f, -9.81f, 0.0f));
    return true;
}

void Physics::Shutdown() {
    delete sPhysicsSystem; sPhysicsSystem = nullptr;
    delete sJobSystem;     sJobSystem = nullptr;
    delete sTempAllocator; sTempAllocator = nullptr;

    UnregisterTypes();
    delete Factory::sInstance;
    Factory::sInstance = nullptr;
}

void Physics::Step(float fixedDt) {
    sPhysicsSystem->Update(fixedDt, 1, sTempAllocator, sJobSystem);
}

JPH::BodyInterface& Physics::GetBodyInterface() {
    return sPhysicsSystem->GetBodyInterface();
}

BodyID Physics::CreateBoxBody(Vec3f pos, Vec3f halfExtents, bool isDynamic) {
    BoxShapeSettings shapeSettings(Vec3(halfExtents.x, halfExtents.y, halfExtents.z));
    ShapeRefC shape = shapeSettings.Create().Get();

    EMotionType motion = isDynamic ? EMotionType::Dynamic : EMotionType::Static;
    ObjectLayer layer  = isDynamic ? Layers::MOVING : Layers::NON_MOVING;

    BodyCreationSettings settings(shape, RVec3(pos.x, pos.y, pos.z), Quat::sIdentity(), motion, layer);
    if (isDynamic) {
        settings.mLinearDamping = 0.05f;
        // Lock X/Z rotation so a player box doesn't tip over on every bump
        settings.mAllowedDOFs = EAllowedDOFs::TranslationX | EAllowedDOFs::TranslationY | EAllowedDOFs::TranslationZ | EAllowedDOFs::RotationY;
    }

    BodyInterface& bi = sPhysicsSystem->GetBodyInterface();
    return bi.CreateAndAddBody(settings, isDynamic ? EActivation::Activate : EActivation::DontActivate);
}

BodyID Physics::CreateStaticMeshBody(const Model& model, Vec3f pos, float scale) {
    if (!sPhysicsSystem) return BodyID();

    return PhysicsShapes::CreateStaticMeshBody(
        sPhysicsSystem->GetBodyInterface(),
        model,
        RVec3(pos.x, pos.y, pos.z),
        Quat::sIdentity(),
        Layers::NON_MOVING,
        MatrixScale(scale, scale, scale)
    );
}

void Physics::DestroyBody(BodyID id) {
    if (id.IsInvalid()) return;
    BodyInterface& bi = sPhysicsSystem->GetBodyInterface();
    bi.RemoveBody(id);
    bi.DestroyBody(id);
}

Vec3f Physics::GetBodyPosition(BodyID id) {
    RVec3 p = sPhysicsSystem->GetBodyInterface().GetPosition(id);
    return { (float)p.GetX(), (float)p.GetY(), (float)p.GetZ() };
}

void Physics::GetBodyTransformMatrix(BodyID id, float outMat16[16]) {
    RMat44 mat = sPhysicsSystem->GetBodyInterface().GetWorldTransform(id);
    for (int col = 0; col < 4; ++col) {
        Vec4 c = mat.GetColumn4(col);
        outMat16[col * 4 + 0] = c.GetX();
        outMat16[col * 4 + 1] = c.GetY();
        outMat16[col * 4 + 2] = c.GetZ();
        outMat16[col * 4 + 3] = c.GetW();
    }
}

void Physics::SetHorizontalVelocity(BodyID id, float vx, float vz) {
    BodyInterface& bi = sPhysicsSystem->GetBodyInterface();
    Vec3 current = bi.GetLinearVelocity(id);
    bi.SetLinearVelocity(id, Vec3(vx, current.GetY(), vz));
    if (vx != 0.0f || vz != 0.0f) {
        bi.ActivateBody(id);
    }
}

void Physics::AddImpulse(BodyID id, Vec3f impulse) {
    BodyInterface& bi = sPhysicsSystem->GetBodyInterface();
    bi.ActivateBody(id);
    bi.AddImpulse(id, Vec3(impulse.x, impulse.y, impulse.z));
}

void Physics::SetBodyYaw(JPH::BodyID id, float yawRadians) {
    if (id.IsInvalid()) return;
    Quat rot = Quat::sRotation(Vec3(0.0f, 1.0f, 0.0f), yawRadians);
    sPhysicsSystem->GetBodyInterface().SetRotation(id, rot, EActivation::Activate);
}

float Physics::GetBodyYaw(JPH::BodyID id) {
    if (id.IsInvalid()) return 0.0f;
    Quat rot = sPhysicsSystem->GetBodyInterface().GetRotation(id);
    
    float siny_cosp = 2.0f * (rot.GetW() * rot.GetY() + rot.GetX() * rot.GetZ());
    float cosy_cosp = 1.0f - 2.0f * (rot.GetY() * rot.GetY() + rot.GetZ() * rot.GetZ());
    return std::atan2(siny_cosp, cosy_cosp);
}