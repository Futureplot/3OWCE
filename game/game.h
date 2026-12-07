#pragma once

namespace Game {
    void Init();
    void FixedUpdate(float fixedDt);
    void FrameUpdate(float frameDt);
    void Draw();
    void Shutdown();
    
    enum class ControlMode {
    OnFoot,
    InCar
};
}