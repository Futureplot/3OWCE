#pragma once

#include <cstdint>
constexpr float PI      = 3.14159265359f;
constexpr float HALF_PI = PI * 0.5f;      // RADIANS: 90 degrees (1.57)
constexpr float TWO_PI  = PI * 2.0f;      // RADIANS: 360 degrees (6.28)

struct Vec2f {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3f {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct ColorRGBA {
    uint8_t r = 255;
    uint8_t g = 255;
    uint8_t b = 255;
    uint8_t a = 255;
};



constexpr float ToDegrees(float radians) {
    return radians * (180.0f / PI);
}

constexpr float ToRadians(float degrees) {
    return degrees * (PI / 180.0f);
}
