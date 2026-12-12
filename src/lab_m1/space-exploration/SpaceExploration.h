#pragma once

#include <random>
#include <string>
#include <vector>

#include "components/simple_scene.h"
#include "lab_m1/space-exploration/camera.h"
#include "lab_m1/space-exploration/scene.h"

namespace m1 {
class SpaceExploration : public gfxc::SimpleScene {
public:
    void Init() override;

private:
    enum Mode { Piloting, Spectator };

    void FrameStart() override;
    void Update(float deltaTimeSeconds) override;

    void OnInputUpdate(float deltaTime, int mods) override;
    void OnKeyPress(int key, int mods) override;
    void OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) override;
    void OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) override;

    void LoadShader(const std::string &name, const std::string &vertex,
                    const std::string &fragment);

    void StartGame();
    glm::vec3 FreeSpot(float radius, const glm::vec3 &low, const glm::vec3 &high);
    float Random(float low, float high);
    glm::vec3 RandomDirection();
    float Axis(int positiveKey, int negativeKey) const;

    void SteerShip(float deltaTime);
    void MoveSpectator(float deltaTime);
    void Fire();

    void UpdateBodies(float deltaTime);
    void UpdateProjectiles(float deltaTime);
    bool HitTarget(const glm::vec3 &position);
    void UpdateParticles(float deltaTime);
    void ResolveCollisions();
    void BumpShip(bool &touching, const glm::vec3 &center, float radius, int damage);
    void Explode(const space::Asteroid &asteroid, const glm::vec3 &impact);
    void PlaceChaseCamera();

    void DrawMesh(const std::string &mesh, Shader *shader, const glm::mat4 &model,
                  const glm::vec3 &color, bool lit = true);
    void DrawScene();
    void DrawSky();
    void DrawBodies();
    void DrawAsteroids();
    void DrawShip(const glm::mat4 &model, const glm::vec3 &bodyColor);
    void DrawHud();

    Mode mode;
    int durability;
    glm::vec3 shipPosition;
    glm::vec3 shipVelocity;
    float shipYaw;

    std::vector<space::Body> bodies;
    std::vector<space::Asteroid> asteroids;
    std::vector<space::Mover> ships;
    std::vector<space::Projectile> projectiles;
    std::vector<space::Particle> particles;

    space::Camera camera;
    glm::mat4 view;
    glm::mat4 projection;
    std::mt19937 rng;
};
} // namespace m1
