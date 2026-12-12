#include "lab_m1/space-exploration/SpaceExploration.h"

#include <algorithm>
#include <cmath>

#include "lab_m1/space-exploration/meshes.h"

using namespace std;
using namespace m1;
using namespace space;

namespace {
const int sunDamage = 20;
const int bodyDamage = 15;
const int asteroidDamage = 10;
const int shipDamage = 5;

const int asteroidCount = 14;
// One autonomous ship per height, all clear of the planets and the sun.
const float shipHeights[] = {12, -12, 20, -20};
const int fragmentCount = 16;

const float thrust = 30;
const float maxSpeed = 25;
const float brake = 35;
const float yawSpeed = 2;
const float spectatorSpeed = 25;
const float mouseSensitivity = 0.003f;

const float projectileSpeed = 80;
const float projectileRange = 150;

const float chaseDistance = 9;
const float chaseHeight = 3.5f;
const float lookAhead = 6;

// In planet radii.
const float ringInner = 1.4f;
const float ringOuter = 2.2f;

// The sun comes first and every planet comes before its satellite, so that UpdateBodies can
// place a body around a parent that has already moved this frame.
const Body bodyTable[] = {
    {7, 0, 0, 0.3f, -1, glm::vec3(1, 0.75f, 0.2f), -1, false},
    {1.5f, 15, 0.5f, 1, 0, glm::vec3(0.7f, 0.45f, 0.3f), -1, false},
    {2.5f, 25, 0.35f, 0.8f, 0, glm::vec3(0.2f, 0.4f, 0.8f), 0, false},
    {2.2f, 35.5f, 0.27f, 0.9f, 0, glm::vec3(0.8f, 0.55f, 0.3f), 1, false},
    {3.5f, 53, 0.18f, 0.6f, 0, glm::vec3(0.85f, 0.7f, 0.45f), -1, true},
    {3, 71, 0.13f, 0.7f, 0, glm::vec3(0.4f, 0.65f, 0.9f), -1, false},
    {2, 85, 0.1f, 1.1f, 0, glm::vec3(0.6f, 0.3f, 0.7f), -1, false},
    {0.5f, 2.8f, 1.6f, 0, 1, glm::vec3(0.6f, 0.6f, 0.6f), -1, false},
    {0.7f, 4.2f, 1.2f, 0, 2, glm::vec3(0.75f, 0.75f, 0.7f), -1, false},
    {0.6f, 3.8f, 1.4f, 0, 3, glm::vec3(0.55f, 0.5f, 0.45f), -1, false},
    {0.9f, 9, 0.9f, 0, 4, glm::vec3(0.7f, 0.8f, 0.75f), -1, false},
    {0.8f, 5, 1, 0, 5, glm::vec3(0.5f, 0.55f, 0.65f), -1, false},
    {0.5f, 3.5f, 1.5f, 0, 6, glm::vec3(0.8f, 0.6f, 0.6f), -1, false},
};

bool Contact(const glm::vec3 &a, float radiusA, const glm::vec3 &b, float radiusB,
             glm::vec3 &push) {
    glm::vec3 delta = a - b;
    float distance = glm::length(delta);
    if (distance > radiusA + radiusB) {
        return false;
    }
    glm::vec3 normal = distance > 0 ? delta / distance : glm::vec3(0, 1, 0);
    push = (radiusA + radiusB - distance) * normal;
    return true;
}

bool Touches(const glm::vec3 &a, float radiusA, const glm::vec3 &b, float radiusB) {
    return glm::distance(a, b) <= radiusA + radiusB;
}

template <typename T>
void Advance(vector<T> &movers, float deltaTime) {
    for (T &mover : movers) {
        if (mover.dying >= 0) {
            mover.dying += deltaTime;
            continue;
        }
        mover.position += mover.velocity * deltaTime;
        for (int axis = 0; axis < 3; axis += 1) {
            float position = mover.position[axis];
            float &velocity = mover.velocity[axis];
            if ((position > mapLimit && velocity > 0) || (position < -mapLimit && velocity < 0)) {
                velocity = -velocity;
            }
        }
    }
    movers.erase(remove_if(movers.begin(), movers.end(),
                           [](const T &mover) { return mover.dying >= dyingTime; }),
                 movers.end());
}
} // namespace

void SpaceExploration::Init() {
    GetCameraInput()->SetActive(false);

    AddMeshToList(CreateSphere("sphere", 24, 36, pi));
    AddMeshToList(CreateSphere("asteroid", 32, 48, pi));
    AddMeshToList(CreateSphere("hemisphere", 12, 36, pi / 2));
    AddMeshToList(CreateBox("box"));
    AddMeshToList(CreateCone("cone", 24));
    AddMeshToList(CreatePrism("prism"));
    AddMeshToList(CreateRing("ring", ringInner, ringOuter, 64));
    AddMeshToList(CreateRect("rect"));

    LoadShader("Color", "VertexShader.glsl", "Color.FS.glsl");
    LoadShader("Planet", "VertexShader.glsl", "Planet.FS.glsl");
    LoadShader("Sky", "VertexShader.glsl", "Sky.FS.glsl");
    LoadShader("Asteroid", "Asteroid.VS.glsl", "Color.FS.glsl");

    rng.seed(random_device()());
    StartGame();
}

void SpaceExploration::LoadShader(const string &name, const string &vertex,
                                  const string &fragment) {
    string dir = PATH_JOIN(window->props.selfDir, SOURCE_PATH::M1, "space-exploration", "shaders");
    Shader *shader = new Shader(name);
    shader->AddShader(PATH_JOIN(dir, vertex), GL_VERTEX_SHADER);
    shader->AddShader(PATH_JOIN(dir, fragment), GL_FRAGMENT_SHADER);
    shader->CreateAndLink();
    shaders[shader->GetName()] = shader;
}

void SpaceExploration::FrameStart() {
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::ivec2 resolution = window->GetResolution();
    glViewport(0, 0, resolution.x, resolution.y);
}

void SpaceExploration::Update(float deltaTimeSeconds) {
    UpdateBodies(deltaTimeSeconds);
    Advance(asteroids, deltaTimeSeconds);
    Advance(ships, deltaTimeSeconds);
    UpdateProjectiles(deltaTimeSeconds);
    UpdateParticles(deltaTimeSeconds);
    ResolveCollisions();

    if (mode == Piloting && durability <= 0) {
        mode = Spectator;
    }
    // The spectator camera starts from the last chase camera pose.
    if (mode == Piloting) {
        PlaceChaseCamera();
    }

    DrawScene();
    DrawHud();
}

void SpaceExploration::StartGame() {
    bodies.assign(begin(bodyTable), end(bodyTable));
    for (Body &body : bodies) {
        body.angle = Random(0, 2 * pi);
    }
    UpdateBodies(0);

    asteroids.clear();
    ships.clear();
    projectiles.clear();
    particles.clear();

    for (int i = 0; i < asteroidCount; i += 1) {
        Asteroid asteroid;
        asteroid.shape = i % shapeCount;
        asteroid.scale = Random(1, 2.5f);
        asteroid.radius = asteroid.scale * (1 + asteroidShapes[asteroid.shape].amplitude);
        asteroid.position = FreeSpot(asteroid.radius, glm::vec3(-90), glm::vec3(90));
        asteroid.velocity = Random(4, 10) * RandomDirection();
        float shade = Random(0.3f, 0.6f);
        asteroid.color = glm::vec3(shade + Random(0, 0.15f), shade, shade - Random(0, 0.1f));
        asteroid.dying = -1;
        asteroid.touching = false;
        asteroids.push_back(asteroid);
    }

    for (float height : shipHeights) {
        Mover ship;
        ship.radius = shipRadius;
        ship.position =
            FreeSpot(shipRadius, glm::vec3(-80, height, -80), glm::vec3(80, height, 80));
        float heading = Random(0, 2 * pi);
        ship.velocity = Random(8, 12) * glm::vec3(cos(heading), 0, sin(heading));
        ship.dying = -1;
        ship.touching = false;
        ships.push_back(ship);
    }

    shipPosition = FreeSpot(shipRadius, glm::vec3(-80, -8, -80), glm::vec3(80, 8, 80));
    shipVelocity = glm::vec3(0);
    shipYaw = YawOf(-shipPosition);
    durability = maxDurability;
    mode = Piloting;
    PlaceChaseCamera();
}

glm::vec3 SpaceExploration::FreeSpot(float radius, const glm::vec3 &low, const glm::vec3 &high) {
    const float margin = 3;
    while (true) {
        glm::vec3 spot(Random(low.x, high.x), Random(low.y, high.y), Random(low.z, high.z));
        auto clear = [&](const glm::vec3 &center, float other) {
            return glm::distance(spot, center) > radius + other + margin;
        };
        bool free = true;
        for (const Body &body : bodies) {
            free = free && clear(body.position, body.radius);
        }
        for (const Asteroid &asteroid : asteroids) {
            free = free && clear(asteroid.position, asteroid.radius);
        }
        for (const Mover &ship : ships) {
            free = free && clear(ship.position, ship.radius);
        }
        if (free) {
            return spot;
        }
    }
}

float SpaceExploration::Random(float low, float high) {
    return uniform_real_distribution<float>(low, high)(rng);
}

glm::vec3 SpaceExploration::RandomDirection() {
    float z = Random(-1, 1);
    float angle = Random(0, 2 * pi);
    float r = sqrt(1 - z * z);
    return glm::vec3(r * cos(angle), r * sin(angle), z);
}

float SpaceExploration::Axis(int positiveKey, int negativeKey) const {
    return (float)window->KeyHold(positiveKey) - (float)window->KeyHold(negativeKey);
}

void SpaceExploration::OnInputUpdate(float deltaTime, int mods) {
    if (mode == Piloting) {
        SteerShip(deltaTime);
    } else {
        MoveSpectator(deltaTime);
    }
}

void SpaceExploration::SteerShip(float deltaTime) {
    shipYaw += yawSpeed * Axis(GLFW_KEY_A, GLFW_KEY_D) * deltaTime;

    glm::vec3 command(Axis(GLFW_KEY_W, GLFW_KEY_S), Axis(GLFW_KEY_E, GLFW_KEY_Q),
                      Axis(GLFW_KEY_LEFT_SHIFT, GLFW_KEY_Z));
    if (glm::length(command) > 1) {
        command = glm::normalize(command);
    }
    glm::vec3 acceleration = thrust * (command.x * Forward(shipYaw) + command.y * Right(shipYaw) +
                                       command.z * glm::vec3(0, 1, 0));
    shipVelocity += acceleration * deltaTime;

    float speed = glm::length(shipVelocity);
    if (window->KeyHold(GLFW_KEY_SPACE) && speed > 0) {
        shipVelocity *= max(0.0f, speed - brake * deltaTime) / speed;
    }
    speed = glm::length(shipVelocity);
    if (speed > maxSpeed) {
        shipVelocity *= maxSpeed / speed;
    }
    shipPosition += shipVelocity * deltaTime;
}

void SpaceExploration::MoveSpectator(float deltaTime) {
    camera.RotateOY(yawSpeed * Axis(GLFW_KEY_A, GLFW_KEY_D) * deltaTime);
    glm::vec3 direction = Axis(GLFW_KEY_W, GLFW_KEY_S) * camera.forward +
                          Axis(GLFW_KEY_E, GLFW_KEY_Q) * camera.right +
                          Axis(GLFW_KEY_LEFT_SHIFT, GLFW_KEY_Z) * glm::vec3(0, 1, 0);
    if (glm::length(direction) > 0) {
        camera.position += spectatorSpeed * deltaTime * glm::normalize(direction);
    }
}

void SpaceExploration::OnKeyPress(int key, int mods) {
    if (key == GLFW_KEY_R && mode == Spectator) {
        StartGame();
    }
}

void SpaceExploration::OnMouseMove(int mouseX, int mouseY, int deltaX, int deltaY) {
    if (mode != Spectator || !window->MouseHold(GLFW_MOUSE_BUTTON_RIGHT)) {
        return;
    }
    camera.RotateOY(-mouseSensitivity * deltaX);
    camera.RotateOX(-mouseSensitivity * deltaY);
}

void SpaceExploration::OnMouseBtnPress(int mouseX, int mouseY, int button, int mods) {
    if (IS_BIT_SET(button, GLFW_MOUSE_BUTTON_LEFT) && mode == Piloting) {
        Fire();
    }
}

void SpaceExploration::Fire() {
    glm::vec3 forward = Forward(shipYaw);
    Projectile projectile;
    projectile.position = shipPosition + (shipRadius + projectileRadius + 0.1f) * forward;
    projectile.direction = forward;
    projectile.traveled = 0;
    projectiles.push_back(projectile);
}

void SpaceExploration::UpdateBodies(float deltaTime) {
    for (Body &body : bodies) {
        body.angle += body.orbitSpeed * deltaTime;
        body.spin += body.spinSpeed * deltaTime;
        glm::vec3 center = body.parent < 0 ? glm::vec3(0) : bodies[body.parent].position;
        body.position = center + body.orbitRadius * glm::vec3(cos(body.angle), 0, sin(body.angle));
    }
}

void SpaceExploration::UpdateProjectiles(float deltaTime) {
    float step = projectileSpeed * deltaTime;
    for (size_t i = 0; i < projectiles.size();) {
        Projectile &projectile = projectiles[i];
        projectile.position += step * projectile.direction;
        projectile.traveled += step;
        if (projectile.traveled >= projectileRange || HitTarget(projectile.position)) {
            projectiles.erase(projectiles.begin() + i);
        } else {
            i += 1;
        }
    }
}

bool SpaceExploration::HitTarget(const glm::vec3 &position) {
    for (Asteroid &asteroid : asteroids) {
        if (asteroid.dying < 0 &&
            Touches(position, projectileRadius, asteroid.position, asteroid.radius)) {
            asteroid.dying = 0;
            Explode(asteroid, position);
            return true;
        }
    }
    for (Mover &ship : ships) {
        if (ship.dying < 0 && Touches(position, projectileRadius, ship.position, ship.radius)) {
            ship.dying = 0;
            return true;
        }
    }
    for (const Body &body : bodies) {
        if (Touches(position, projectileRadius, body.position, body.radius)) {
            return true;
        }
    }
    return false;
}

void SpaceExploration::Explode(const Asteroid &asteroid, const glm::vec3 &impact) {
    for (int i = 0; i < fragmentCount; i += 1) {
        Particle particle;
        particle.position = impact;
        particle.velocity = Random(6, 16) * RandomDirection();
        particle.color = asteroid.color;
        particle.size = Random(0.2f, 0.5f);
        particle.maxLife = Random(0.6f, 1.2f);
        particle.life = particle.maxLife;
        particles.push_back(particle);
    }
}

void SpaceExploration::UpdateParticles(float deltaTime) {
    for (Particle &particle : particles) {
        particle.position += particle.velocity * deltaTime;
        particle.life -= deltaTime;
    }
    particles.erase(remove_if(particles.begin(), particles.end(),
                              [](const Particle &particle) { return particle.life <= 0; }),
                    particles.end());
}

void SpaceExploration::ResolveCollisions() {
    glm::vec3 push;
    for (size_t i = 0; i < asteroids.size(); i += 1) {
        Asteroid &asteroid = asteroids[i];
        if (asteroid.dying >= 0) {
            continue;
        }
        for (const Body &body : bodies) {
            if (Contact(asteroid.position, asteroid.radius, body.position, body.radius, push)) {
                asteroid.position += push;
            }
        }
        for (const Mover &ship : ships) {
            if (ship.dying < 0 &&
                Contact(asteroid.position, asteroid.radius, ship.position, ship.radius, push)) {
                asteroid.position += push;
            }
        }
        for (size_t j = i + 1; j < asteroids.size(); j += 1) {
            Asteroid &other = asteroids[j];
            if (other.dying < 0 &&
                Contact(asteroid.position, asteroid.radius, other.position, other.radius, push)) {
                asteroid.position += push / 2.0f;
                other.position -= push / 2.0f;
            }
        }
    }

    if (mode != Piloting) {
        return;
    }
    for (Body &body : bodies) {
        BumpShip(body.touching, body.position, body.radius,
                 body.parent < 0 ? sunDamage : bodyDamage);
    }
    for (Asteroid &asteroid : asteroids) {
        if (asteroid.dying < 0) {
            BumpShip(asteroid.touching, asteroid.position, asteroid.radius, asteroidDamage);
        }
    }
    for (Mover &ship : ships) {
        if (ship.dying < 0) {
            BumpShip(ship.touching, ship.position, ship.radius, shipDamage);
        }
    }
}

// Damage is taken only on the first frame of a contact, however long the two keep touching.
void SpaceExploration::BumpShip(bool &touching, const glm::vec3 &center, float radius, int damage) {
    glm::vec3 push;
    bool contact = Contact(shipPosition, shipRadius, center, radius, push);
    if (contact) {
        shipPosition += push;
        if (!touching) {
            durability -= damage;
        }
    }
    touching = contact;
}

void SpaceExploration::PlaceChaseCamera() {
    glm::vec3 forward = Forward(shipYaw);
    glm::vec3 up(0, 1, 0);
    camera.Set(shipPosition - chaseDistance * forward + chaseHeight * up,
               shipPosition + lookAhead * forward, up);
}
