#pragma once

#include <cmath>

#include "utils/glm_utils.h"

namespace space {
const float pi = (float)M_PI;

// Asteroids and ships turn back once they pass this coordinate on any axis.
const float mapLimit = 100;
const float dyingTime = 0.5f;
// Encloses the wing tips, which are the farthest part of the ship model.
const float shipRadius = 2.4f;
const float projectileRadius = 0.3f;
const int maxDurability = 100;

struct Body {
    float radius;
    float orbitRadius;
    float orbitSpeed;
    float spinSpeed;
    // Index of the body it orbits, or -1 for the sun.
    int parent;
    glm::vec3 color;
    // Index into the planet patterns, or -1 for a uniform colour.
    int pattern;
    bool hasRing;
    float angle;
    float spin;
    glm::vec3 position;
    bool touching;
};

struct Mover {
    glm::vec3 position;
    glm::vec3 velocity;
    float radius;
    // Seconds since a projectile hit it, negative while it is intact.
    float dying;
    // Whether it touched the player's ship on the previous frame.
    bool touching;
};

struct Asteroid : Mover {
    int shape;
    float scale;
    glm::vec3 color;
};

struct Projectile {
    glm::vec3 position;
    glm::vec3 direction;
    float traveled;
};

struct Particle {
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec3 color;
    float size;
    float life;
    float maxLife;
};

// Parameters of P' = P + amplitude * f(frequency * P + offset) * N in Asteroid.VS.glsl.
struct AsteroidShape {
    float amplitude;
    float frequency;
    glm::vec3 offset;
};

const int shapeCount = 4;
const AsteroidShape asteroidShapes[shapeCount] = {
    {0.25f, 1.8f, glm::vec3(0, 0, 0)},
    {0.35f, 2.5f, glm::vec3(11.3f, 4.1f, 7.7f)},
    {0.2f, 3.5f, glm::vec3(23.5f, 17.2f, 3.9f)},
    {0.4f, 1.3f, glm::vec3(5.2f, 31.7f, 13.1f)},
};

// The ship model faces -Z, so a yaw of 0 flies towards -Z.
inline glm::vec3 Forward(float yaw) {
    return glm::vec3(-std::sin(yaw), 0, -std::cos(yaw));
}

inline glm::vec3 Right(float yaw) {
    return glm::vec3(std::cos(yaw), 0, -std::sin(yaw));
}

inline float YawOf(const glm::vec3 &direction) {
    return std::atan2(-direction.x, -direction.z);
}

inline float Shrink(const Mover &mover) {
    return mover.dying < 0 ? 1 : 1 - mover.dying / dyingTime;
}
} // namespace space
