// physics_shapes.h
#pragma once

#include "raylib.h"
#include "raymath.h"
#include <Jolt/Jolt.h>
#include <Jolt/Physics/Body/BodyID.h>
#include <Jolt/Physics/Body/BodyInterface.h>
#include <Jolt/Physics/Collision/Shape/Shape.h>

namespace PhysicsShapes {
    // Builds a static Jolt MeshShape from all meshes in a Raylib Model.
    // localTransform bakes any model scale/rotation offset into the physics mesh.
    JPH::RefConst<JPH::Shape> BuildStaticMeshShape(const Model& model, Matrix localTransform = MatrixIdentity());

    // Creates and adds a static body to Jolt's BodyInterface.
    JPH::BodyID CreateStaticMeshBody(
        JPH::BodyInterface& bodyInterface,
        const Model& model,
        JPH::RVec3Arg worldPos,
        JPH::QuatArg worldRot,
        JPH::ObjectLayer layer,
        Matrix localTransform = MatrixIdentity()
    );
    struct CompoundPart {
        JPH::RefConst<JPH::Shape> shape;
        JPH::Vec3 localPos = JPH::Vec3::sZero();
        JPH::Quat localRot = JPH::Quat::sIdentity();
    };

    JPH::RefConst<JPH::Shape> BuildStaticCompoundShape(const std::vector<CompoundPart>& parts);
}