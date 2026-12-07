#pragma once
#include <cstdint>
#include "math_types.h"
#include "visibles.h"

using EntityID = uint32_t;
constexpr EntityID INVALID_ENTITY = 0;

// Abstracted input keys so Game stays decoupled from Raylib keycodes
enum class KeyCode {
    Q,W,E,R,T,Y,U,I,O,P,A,S,D,F,G,H,J,K,L,Z,X,C,V,B,N,M,
    Up, Down, Left, Right,
    Space, Shift, Escape
};

// Callback signature so Engine can tick Game on the fixed physics step
using FixedUpdateFn = void(*)(float fixedDt);
using DrawUpdateFn = void(*)();

namespace Engine {
    // Lifecycle
    bool Init(int windowWidth, int windowHeight, const char* title);
    using FrameUpdateFn = void(*)(float frameDt);
    void Run(FixedUpdateFn onFixedUpdate, FrameUpdateFn onFrameUpdate = nullptr, DrawUpdateFn onDraw = nullptr);
    void Shutdown();

    // Entity creation and removal
    EntityID CreateBox(Vec3f pos, Vec3f halfExtents, bool isDynamic, ColorRGBA color);
    void DestroyEntity(EntityID id);
    void SetVisible(EntityID id, VisibleId visibleId);
    bool CreateStaticMeshCollider(const char* modelPath, float x, float y, float z, float scale = 1.0f);
    // Transform & Physics commands
    Vec3f GetPosition(EntityID id);
    void SetHorizontalVelocity(EntityID id, float vx, float vz);
    void AddImpulse(EntityID id, Vec3f impulse);

    // Camera control
    void SetCamera(Vec3f position, Vec3f target);

    // Input queries
    bool IsKeyDown(KeyCode key);
    bool IsKeyPressed(KeyCode key);
    enum CursorState {
        Locked,
        Unlocked
    };
    void SetCursorState(CursorState state);
    Vec2f GetMouseDelta();
    void SetYaw(EntityID id, float yawRadians);
    float GetYaw(EntityID id);




}