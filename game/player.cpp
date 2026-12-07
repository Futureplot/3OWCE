#include "player.h"
#include "game.h"
#include <cmath>
#include "engine.h"
#include "visibles.h"
#include <iostream>
#include "math_types.h"
namespace {
    EntityID sEntity = INVALID_ENTITY;
    PlayerConfig sConfig{};
    float sYaw = 0.0f;
    float pYaw = 0.0f;
    float sPitch = 0.35f;
    float sCamDist = 12.0f;
    float sSensitivity = 0.003f;
    bool sActive = true;
    int sCurrentAnim = -1;

    VisibleId rourke = INVALID_VISIBLE;
    // idle
    int sIdleAnim = 2;
    int sMoveAnim = 5;
}

void Player::Spawn(const PlayerConfig& cfg) {
    if (rourke == INVALID_VISIBLE) {
        rourke = Visibles::Create("Assets/JACKROURKE/Animations/rourke.glb", "Assets/JACKROURKE/Animations/rourke.glb", 10.0f, Vec3f{ 1.57079633f, pYaw, 0.0f }, false);
    }
    sConfig = cfg;

    sEntity = Engine::CreateBox(sConfig.spawnPos, sConfig.halfExtents, true, sConfig.color);
    Engine::SetVisible(sEntity, rourke);
    sActive = true;
    Visibles::SetAnim(rourke, 2, 1.0f, true); // idle
    Engine::SetCursorState(Engine::CursorState::Locked);

}

void Player::Update(float fixedDt) {
    (void)fixedDt;
    if (sEntity == INVALID_ENTITY) return;

    Vec2f delta = Engine::GetMouseDelta();
    sYaw -= delta.x * sSensitivity;
    Visibles::SetYaw(rourke, pYaw + PI);
    sPitch += delta.y * sSensitivity;

    // Clamp pitch so camera doesn't flip upside down or clip underground
    if (sPitch < 0.08f) sPitch = 0.08f;
    if (sPitch > 1.25f) sPitch = 1.25f;
    
    Vec3f p = Engine::GetPosition(sEntity);

    if (sActive) {
        float forwardIn = 0.0f;
        float rightIn = 0.0f;

        if (Engine::IsKeyDown(KeyCode::W)) forwardIn += 1.0f;
        if (Engine::IsKeyDown(KeyCode::S)) forwardIn -= 1.0f;
        if (Engine::IsKeyDown(KeyCode::D)) rightIn += 1.0f;
        if (Engine::IsKeyDown(KeyCode::A)) rightIn -= 1.0f;

        if (forwardIn != 0.0f && rightIn != 0.0f) {
            constexpr float INV_SQRT2 = 0.70710678f;
            forwardIn *= INV_SQRT2;
            rightIn *= INV_SQRT2;
        }

        // Camera forward on XZ plane
        float fwdX = -std::sin(sYaw);
        float fwdZ = -std::cos(sYaw);
        // Right vector perpendicular to forward
        float rightX = std::cos(sYaw);
        float rightZ = -std::sin(sYaw);
        
        float vx = (fwdX * forwardIn + rightX * rightIn) * sConfig.moveSpeed;
        float vz = (fwdZ * forwardIn + rightZ * rightIn) * sConfig.moveSpeed;

        Engine::SetHorizontalVelocity(sEntity, vx, vz);
        
        bool moving = (vx * vx + vz * vz) > 0.01f;
        
        if (moving) {
            pYaw = sYaw;
            std::cout<< "Player Yaw: " << pYaw << std::endl;
            Visibles::SetYaw(rourke, pYaw + PI); 
            Visibles::SetAnim(rourke, sMoveAnim, 1.0f, true); // walk
        } else {
            Visibles::SetAnim(rourke, sIdleAnim, 1.0f, true); // idle
        }
        }

    

    // Orbit camera around player
    float horizDist = std::cos(sPitch) * sCamDist;
    float camX = p.x + std::sin(sYaw) * horizDist;
    float camY = p.y + std::sin(sPitch) * sCamDist + 1.0f;
    float camZ = p.z + std::cos(sYaw) * horizDist;

    Engine::SetCamera({ camX, camY, camZ }, { p.x, p.y + sConfig.camLookHeight, p.z });
}

void Player::Despawn() {
    if (sEntity != INVALID_ENTITY) {
        Engine::DestroyEntity(sEntity);
        sEntity = INVALID_ENTITY;
        sActive = false;
    }
}

bool Player::IsValid() {
    return sEntity != INVALID_ENTITY && sActive;
}

EntityID Player::GetEntity() {
    return sEntity;
}

Vec3f Player::GetPosition() {
    if (sEntity == INVALID_ENTITY) return { 0.0f, 0.0f, 0.0f };
    return Engine::GetPosition(sEntity);
}