// physics_shapes.cpp
#include "physics_shapes.h"
#include <Jolt/Physics/Body/Body.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/EActivation.h>
#include <vector>

namespace {
    JPH::Vec3 ToJoltTransformed(const float* v, int idx, Matrix mat) {
        Vector3 p = { v[idx * 3 + 0], v[idx * 3 + 1], v[idx * 3 + 2] };
        Vector3 tp = Vector3Transform(p, mat);
        return JPH::Vec3(tp.x, tp.y, tp.z);
    }
}

namespace PhysicsShapes {

JPH::RefConst<JPH::Shape> BuildStaticMeshShape(const Model& model, Matrix localTransform) {
    JPH::TriangleList triangles;

    for (int m = 0; m < model.meshCount; ++m) {
        const Mesh& mesh = model.meshes[m];
        if (mesh.vertices == nullptr || mesh.vertexCount < 3) continue;

        Matrix fullMat = MatrixMultiply(model.transform, localTransform);

        if (mesh.indices != nullptr && mesh.triangleCount > 0) {
            triangles.reserve(triangles.size() + static_cast<size_t>(mesh.triangleCount));
            for (int t = 0; t < mesh.triangleCount; ++t) {
                int i0 = mesh.indices[t * 3 + 0];
                int i1 = mesh.indices[t * 3 + 1];
                int i2 = mesh.indices[t * 3 + 2];

                triangles.emplace_back(
                    ToJoltTransformed(mesh.vertices, i0, fullMat),
                    ToJoltTransformed(mesh.vertices, i1, fullMat),
                    ToJoltTransformed(mesh.vertices, i2, fullMat)
                );
            }
        } else {
            int triCount = mesh.vertexCount / 3;
            triangles.reserve(triangles.size() + static_cast<size_t>(triCount));
            for (int t = 0; t < triCount; ++t) {
                int base = t * 3;
                triangles.emplace_back(
                    ToJoltTransformed(mesh.vertices, base + 0, fullMat),
                    ToJoltTransformed(mesh.vertices, base + 1, fullMat),
                    ToJoltTransformed(mesh.vertices, base + 2, fullMat)
                );
            }
        }
    }

    if (triangles.empty()) return nullptr;

    JPH::MeshShapeSettings settings(triangles);
    JPH::ShapeSettings::ShapeResult result = settings.Create();
    if (result.HasError()) {
        TraceLog(LOG_ERROR, "Jolt MeshShape error: %s", result.GetError().c_str());
        return nullptr;
    }

    return result.Get();
}

JPH::BodyID CreateStaticMeshBody(
    JPH::BodyInterface& bodyInterface,
    const Model& model,
    JPH::RVec3Arg worldPos,
    JPH::QuatArg worldRot,
    JPH::ObjectLayer layer,
    Matrix localTransform
) {
    JPH::RefConst<JPH::Shape> shape = BuildStaticMeshShape(model, localTransform);
    if (!shape) return JPH::BodyID();

    JPH::BodyCreationSettings bodySettings(
        shape,
        worldPos,
        worldRot,
        JPH::EMotionType::Static,
        layer
    );

    JPH::Body* body = bodyInterface.CreateBody(bodySettings);
    if (!body) return JPH::BodyID();

    JPH::BodyID id = body->GetID();
    bodyInterface.AddBody(id, JPH::EActivation::DontActivate);
    return id;
}

} // namespace PhysicsShapes

struct CompoundPart {
    JPH::RefConst<JPH::Shape> shape;
    JPH::Vec3 localPos = JPH::Vec3::sZero();
    JPH::Quat localRot = JPH::Quat::sIdentity();
};

JPH::RefConst<JPH::Shape> BuildStaticCompoundShape(const std::vector<CompoundPart>& parts);