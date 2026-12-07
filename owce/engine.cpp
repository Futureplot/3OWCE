#include "visibles.h"
#include "engine.h"
#include "world_pool.h"
#include "physics.h"
#include "physics_shapes.h"
#include "raylib.h"
#include "rlgl.h"

namespace {
    Camera3D sCamera = { 0 };
    Model sUnitCubeModel = { 0 };
    struct StaticColliderEntry {
        Model model{};
        bool ownsModel = false;
        Vector3 pos{ 0.0f, 0.0f, 0.0f };
        float scale = 1.0f;
        JPH::BodyID bodyId{};
    };

    std::vector<StaticColliderEntry> sStaticColliders;
    int ToRaylibKey(KeyCode key) {
        switch (key) {
            case KeyCode::Q:      return KEY_Q;
            case KeyCode::W:      return KEY_W;
            case KeyCode::E:      return KEY_E;
            case KeyCode::R:      return KEY_R;
            case KeyCode::T:      return KEY_T;
            case KeyCode::Y:      return KEY_Y;
            case KeyCode::U:      return KEY_U;
            case KeyCode::I:      return KEY_I;
            case KeyCode::O:      return KEY_O;
            case KeyCode::P:      return KEY_P;
            
            case KeyCode::A:      return KEY_A;
            case KeyCode::S:      return KEY_S;
            case KeyCode::D:      return KEY_D;
            case KeyCode::F:      return KEY_F;
            case KeyCode::G:      return KEY_G;
            case KeyCode::H:      return KEY_H;
            case KeyCode::J:      return KEY_J;
            case KeyCode::K:      return KEY_K;
            case KeyCode::L:      return KEY_L;

            case KeyCode::Z:      return KEY_Z;
            case KeyCode::X:      return KEY_X;
            case KeyCode::C:      return KEY_C;
            case KeyCode::V:      return KEY_V;
            case KeyCode::B:      return KEY_B;
            case KeyCode::N:      return KEY_N;
            case KeyCode::M:      return KEY_M;
            case KeyCode::Up:     return KEY_UP;
            case KeyCode::Down:   return KEY_DOWN;
            case KeyCode::Left:   return KEY_LEFT;
            case KeyCode::Right:  return KEY_RIGHT;
            case KeyCode::Space:  return KEY_SPACE;
            case KeyCode::Shift:  return KEY_LEFT_SHIFT;
            case KeyCode::Escape: return KEY_ESCAPE;
            default:              return 0;
        }
    }
}

bool Engine::Init(int windowWidth, int windowHeight, const char* title) {
    InitWindow(windowWidth, windowHeight, title);
    SetTargetFPS(144);

    
    WorldPool::Clear();
    
    if (!Physics::Init()) {
        CloseWindow();
        return false;
    }
    Visibles::Init();

    sCamera.position   = { 0.0f, 10.0f, 15.0f };
    sCamera.target     = { 0.0f, 0.0f, 0.0f };
    sCamera.up         = { 0.0f, 1.0f, 0.0f };
    sCamera.fovy       = 60.0f;
    sCamera.projection = CAMERA_PERSPECTIVE;

    // 1x1x1 unit cube scaled per entity via transform matrix
    sUnitCubeModel = LoadModelFromMesh(GenMeshCube(1.0f, 1.0f, 1.0f));
    return true;
}

void Engine::Run(FixedUpdateFn onFixedUpdate, FrameUpdateFn onFrameUpdate, DrawUpdateFn onDraw) {
    constexpr double FIXED_DT = 1.0 / 60.0;
    constexpr double MAX_FRAME_DT = 0.25;
    double accumulator = 0.0;

    while (!WindowShouldClose()) {
        double dt = GetFrameTime();
        if (dt > MAX_FRAME_DT) dt = MAX_FRAME_DT;
        accumulator += dt;

        while (accumulator >= FIXED_DT) {
            if (onFixedUpdate) onFixedUpdate((float)FIXED_DT);
            Physics::Step((float)FIXED_DT);
            Visibles::Update((float)FIXED_DT);
            accumulator -= FIXED_DT;
        }

        if (onFrameUpdate) {
            onFrameUpdate((float)dt);
            Visibles::Update((float)dt);
        }

        
        

        BeginDrawing();
            ClearBackground({ 25, 28, 34, 255 });

            BeginMode3D(sCamera);
                DrawGrid(60, 2.0f);

                EntitySlot* slots = WorldPool::GetRawArray();
                for (uint32_t i = 1; i < MAX_ENTITIES; ++i) {
                    if (!slots[i].active) continue;

                    float mat16[16];
                    Physics::GetBodyTransformMatrix(slots[i].bodyId, mat16);

                    if (slots[i].visibleId != INVALID_VISIBLE) {
                        Visibles::Draw(slots[i].visibleId, mat16[12], mat16[13] + slots[i].visualYOffset, mat16[14], slots[i].visualScale);
                        continue;
                    }
                    // EXISTING: Unit cube fallback for boxes, walls, and unskinned props
                    float sx = slots[i].halfExtents.x * 2.0f;
                    float sy = slots[i].halfExtents.y * 2.0f;
                    float sz = slots[i].halfExtents.z * 2.0f;

                    rlPushMatrix();
                        rlMultMatrixf(mat16);
                        rlScalef(sx, sy, sz);
                        Color c = { slots[i].color.r, slots[i].color.g, slots[i].color.b, slots[i].color.a };
                        DrawModel(sUnitCubeModel, { 0.0f, 0.0f, 0.0f }, 1.0f, c);
                        DrawModelWires(sUnitCubeModel, { 0.0f, 0.0f, 0.0f }, 1.0f, BLACK);
                    rlPopMatrix();
                }
                if (onDraw) onDraw();
            EndMode3D();

            DrawFPS(12, 12);
        EndDrawing();
    }
}
void Engine::Shutdown() {
    EntitySlot* slots = WorldPool::GetRawArray();
    for (uint32_t i = 1; i < MAX_ENTITIES; ++i) {
        if (slots[i].active) {
            Physics::DestroyBody(slots[i].bodyId);
            WorldPool::Free(i);
        }
    }

    for (StaticColliderEntry& collider : sStaticColliders) {
        Physics::DestroyBody(collider.bodyId);
        if (collider.ownsModel) {
            UnloadModel(collider.model);
        }
    }
    sStaticColliders.clear();

    UnloadModel(sUnitCubeModel);
    Visibles::Shutdown();
    Physics::Shutdown();
    CloseWindow();
}

EntityID Engine::CreateBox(Vec3f pos, Vec3f halfExtents, bool isDynamic, ColorRGBA color) {
    JPH::BodyID bodyId = Physics::CreateBoxBody(pos, halfExtents, isDynamic);
    if (bodyId.IsInvalid()) return INVALID_ENTITY;

    EntityID id = WorldPool::Allocate(bodyId, halfExtents, color);
    if (id == INVALID_ENTITY) {
        Physics::DestroyBody(bodyId);
    }
    return id;
}

bool Engine::CreateStaticMeshCollider(const char* modelPath, float x, float y, float z, float scale) {
    if (!modelPath) return false;

    // Grab your existing Jolt BodyInterface (adjust getter/member name to match your engine.cpp)
    JPH::BodyInterface& bodyInterface = Physics::GetBodyInterface();
    Model mdl = LoadModel(modelPath);
    if (mdl.meshCount == 0) {
        UnloadModel(mdl);
        return false;
    }

    Matrix localScale = MatrixScale(scale, scale, scale);
    JPH::BodyID bodyId = PhysicsShapes::CreateStaticMeshBody(
        bodyInterface,
        mdl,
        JPH::RVec3(x, y, z),
        JPH::Quat::sIdentity(),
        Physics::Layers::NON_MOVING,
        localScale
    );

    if (bodyId.IsInvalid()) {
        UnloadModel(mdl);
        return false;
    }

    sStaticColliders.push_back({ mdl, true, { x, y, z }, scale, bodyId });
    return true;
}

void Engine::SetVisible(EntityID id, VisibleId visibleId) {
    EntitySlot* slot = WorldPool::Get(id);
    if (!slot) return;
    slot->visibleId = visibleId;
}

void Engine::DestroyEntity(EntityID id) {
    EntitySlot* slot = WorldPool::Get(id);
    if (!slot) return;

    Physics::DestroyBody(slot->bodyId);
    WorldPool::Free(id);
}

Vec3f Engine::GetPosition(EntityID id) {
    EntitySlot* slot = WorldPool::Get(id);
    if (!slot) return { 0.0f, 0.0f, 0.0f };
    return Physics::GetBodyPosition(slot->bodyId);
}

void Engine::SetHorizontalVelocity(EntityID id, float vx, float vz) {
    EntitySlot* slot = WorldPool::Get(id);
    if (!slot) return;
    Physics::SetHorizontalVelocity(slot->bodyId, vx, vz);
}

void Engine::AddImpulse(EntityID id, Vec3f impulse) {
    EntitySlot* slot = WorldPool::Get(id);
    if (!slot) return;
    Physics::AddImpulse(slot->bodyId, impulse);
}

void Engine::SetCamera(Vec3f position, Vec3f target) {
    sCamera.position = { position.x, position.y, position.z };
    sCamera.target   = { target.x, target.y, target.z };
}

bool Engine::IsKeyDown(KeyCode key) {
    return ::IsKeyDown(ToRaylibKey(key));
}
// INPUT SHIT
bool Engine::IsKeyPressed(KeyCode key) {
    return ::IsKeyPressed(ToRaylibKey(key));
}
enum CursorState {
    Locked,
    Unlocked
};
void Engine::SetCursorState(CursorState state) {

    switch(state) {
        case CursorState::Locked: DisableCursor(); break;
        case CursorState::Unlocked: EnableCursor(); break;
    }

}

Vec2f Engine::GetMouseDelta() {
    Vector2 d = ::GetMouseDelta();
    return { d.x, d.y };
}

void Engine::SetYaw(EntityID id, float yawRadians) {
    EntitySlot* slot = WorldPool::Get(id);
    if (!slot) return;
    Physics::SetBodyYaw(slot->bodyId, yawRadians);
}

float Engine::GetYaw(EntityID id) {
    
    EntitySlot* slot = WorldPool::Get(id);
    if (!slot) return 0.0f;
    return Physics::GetBodyYaw(slot->bodyId);
}





