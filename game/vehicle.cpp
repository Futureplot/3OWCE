#include "vehicle.h"
#include "player.h"
#include <cmath>

namespace {
    EntityID sCar = INVALID_ENTITY;
    float sYaw = 0.0f;
    float sSpeed = 0.0f;
}

void Vehicle::Spawn(Vec3f pos) {
    // Longer/wider than player box so it actually looks like a car block
    sCar = Engine::CreateBox(pos, { 1.0f, 0.6f, 2.0f }, true, { 190, 45, 45, 255 });
    sYaw = 0.0f;
    sSpeed = 0.0f;
}

void Vehicle::Update(float fixedDt, bool controlled) {
    if (sCar == INVALID_ENTITY) return;

    float targetSpeed = 0.0f;
    float turnRate = 2.4f;

    if (controlled) {
        if (Engine::IsKeyDown(KeyCode::W)) targetSpeed += 16.0f;
        if (Engine::IsKeyDown(KeyCode::S)) targetSpeed -= 9.0f;

        float steer = 0.0f;
        if (Engine::IsKeyDown(KeyCode::A)) steer += 1.0f;
        if (Engine::IsKeyDown(KeyCode::D)) steer -= 1.0f;

        // Only turn meaningfully when moving so it doesn't spin like a turret parked
        float reverseSign = (sSpeed < -0.2f) ? -1.0f : 1.0f;
        sYaw += steer * turnRate * reverseSign * fixedDt;
        Engine::SetYaw(sCar, sYaw);
    }

    // Smooth accel / braking drag
    float rate = controlled ? 10.0f : 6.0f;
    float diff = targetSpeed - sSpeed;
    float maxStep = rate * fixedDt;
    if (diff > maxStep) diff = maxStep;
    if (diff < -maxStep) diff = -maxStep;
    sSpeed += diff;

    float fwdX = -std::sin(sYaw);
    float fwdZ = -std::cos(sYaw);
    Engine::SetHorizontalVelocity(sCar, fwdX * sSpeed, fwdZ * sSpeed);
}

Vec3f Vehicle::GetPosition() {
    if (sCar == INVALID_ENTITY) return { 0.0f, 0.0f, 0.0f };
    return Engine::GetPosition(sCar);
}

float Vehicle::GetYaw() {
    if (sCar == INVALID_ENTITY) return 0.0f;
    return Engine::GetYaw(sCar);
}

void Vehicle::Despawn() {
    if (sCar != INVALID_ENTITY) {
        Engine::DestroyEntity(sCar);
        sCar = INVALID_ENTITY;
    }
}