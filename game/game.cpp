#include "game.h"
#include "player.h"
#include "engine.h"
#include "vehicle.h"    
#include "raylib.h"
#include <cmath>
namespace {
    float vcamYaw = 0.0f;
    float vcamPitch = 0.35f;
    float vCamDist = 12.0f;
    float vcSensitivity = 0.003f;
    Game::ControlMode sMode = Game::ControlMode::OnFoot;
    Model sRawModel{};
}




void Game::Init() {
    // Floor (top at y = 0.0f)
    Engine::CreateBox({ 0.0f, -0.5f, 0.0f }, { 40.0f, 0.5f, 40.0f }, false, { 65, 70, 78, 255 });

    // Static obstacles
    Engine::CreateBox({ -5.0f, 1.0f, -6.0f }, { 2.0f, 1.0f, 2.0f }, false, { 120, 125, 135, 255 });
    Engine::CreateBox({ 6.0f, 1.5f, -4.0f }, { 1.5f, 1.5f, 3.0f }, false, { 120, 125, 135, 255 });

    // Pushable dynamic boxes
    Engine::CreateBox({ 0.0f, 0.75f, -5.0f }, { 0.75f, 0.75f, 0.75f }, true, { 220, 140, 40, 255 });
    Engine::CreateBox({ 2.2f, 0.75f, -5.5f }, { 0.75f, 0.75f, 0.75f }, true, { 220, 140, 40, 255 });
    /*sRawModel = LoadModel("Assets/JACKROURKE/Animations/rourke.glb");*/
    PlayerConfig playerCfg{};
    Player::Spawn(playerCfg);
    
    sMode = ControlMode::OnFoot;
    vcamYaw = 0.0f;
    vcamPitch = 0.35f;
    Vehicle::Spawn({ 3.0f, 0.8f, 3.0f });
}

void Game::Draw() {
    if (sRawModel.meshCount > 0) {
        DrawModel(sRawModel, { -4.0f, 0.0f, 0.0f }, 1.0f, WHITE);
    }
}

void Game::FixedUpdate(float fixedDt) {
    if (sMode == ControlMode::OnFoot) {
        Player::Update(fixedDt);
    }
    Vehicle::Update(fixedDt, sMode == ControlMode::InCar);
}

void Game::FrameUpdate(float frameDt) {
    (void)frameDt;

    if (Engine::IsKeyPressed(KeyCode::E)) {
        if (sMode == ControlMode::OnFoot) {
            const auto playerPosition = Player::GetPosition();
            const auto vehiclePosition = Vehicle::GetPosition();
            const float dx = playerPosition.x - vehiclePosition.x;
            const float dy = playerPosition.y - vehiclePosition.y;
            const float dz = playerPosition.z - vehiclePosition.z;

            if (dx * dx + dy * dy + dz * dz < 3.0f * 3.0f) {
                Player::Despawn();
                sMode = ControlMode::InCar;
            }
        } else {
            const auto vehiclePosition = Vehicle::GetPosition();
            PlayerConfig playerCfg{};
            playerCfg.spawnPos = {
                vehiclePosition.x - 3.0f,
                vehiclePosition.y,
                vehiclePosition.z
            };
            Player::Spawn(playerCfg);
            sMode = ControlMode::OnFoot;
        }
    }

    if (sMode == ControlMode::InCar) {
        const Vec2f mouseDelta = Engine::GetMouseDelta();
        vcamYaw -= mouseDelta.x * vcSensitivity;
        vcamPitch += mouseDelta.y * vcSensitivity;

        if (vcamPitch < 0.08f) vcamPitch = 0.08f;
        if (vcamPitch > 1.25f) vcamPitch = 1.25f;

        const auto vehiclePosition = Vehicle::GetPosition();
        const float orbitYaw = Vehicle::GetYaw() + vcamYaw;
        const float horizDist = std::cos(vcamPitch) * vCamDist;
        const float camX = vehiclePosition.x + std::sin(orbitYaw) * horizDist;
        const float camY = vehiclePosition.y + std::sin(vcamPitch) * vCamDist + 1.0f;
        const float camZ = vehiclePosition.z + std::cos(orbitYaw) * horizDist;

        Engine::SetCamera(
            { camX, camY, camZ },
            { vehiclePosition.x, vehiclePosition.y + 1.0f, vehiclePosition.z }
        );
    }
}

void Game::Shutdown() {
    Player::Despawn();
    Vehicle::Despawn();
    if (sRawModel.meshCount > 0) {
        UnloadModel(sRawModel);
        sRawModel = {};
    }
}