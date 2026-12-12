#include "lab_m1/space-exploration/SpaceExploration.h"

#include <algorithm>

using namespace std;
using namespace m1;
using namespace space;

namespace {
const glm::vec3 playerBodyColor(0.6f, 0.62f, 0.68f);
const glm::vec3 enemyBodyColor(0.6f, 0.15f, 0.15f);
const glm::vec3 cockpitColor(0.3f, 0.85f, 0.95f);
const glm::vec3 thrusterColor(0.95f, 0.5f, 0.1f);
const glm::vec3 wingColor(0.2f, 0.35f, 0.85f);
const glm::vec3 ringColor(0.55f, 0.75f, 0.8f);
const glm::vec3 projectileColor(0.3f, 1, 0.3f);
const glm::vec3 barBackColor(0.15f, 0.15f, 0.18f);
const glm::vec3 barEmptyColor(0.85f, 0.15f, 0.15f);
const glm::vec3 barFullColor(0.2f, 0.8f, 0.3f);

const float ringTilt = 0.35f;
const float skyRadius = 500;

const float barMargin = 20;
const glm::vec2 barSize(300, 18);

struct PlanetPattern {
    float frequency;
    glm::vec3 offset;
};

// Indexed by Body::pattern, which also picks the colouring in Planet.FS.glsl.
const PlanetPattern planetPatterns[] = {
    {3, glm::vec3(4.2f, 1.3f, 7.9f)},
    {4.5f, glm::vec3(17.1f, 9.4f, 2.6f)},
};

glm::mat4 Place(const glm::vec3 &position, float scale) {
    return glm::scale(glm::translate(glm::mat4(1), position), glm::vec3(scale));
}
} // namespace

void SpaceExploration::DrawMesh(const string &mesh, Shader *shader, const glm::mat4 &model,
                                const glm::vec3 &color, bool lit) {
    shader->Use();
    glUniformMatrix4fv(shader->loc_model_matrix, 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(shader->loc_view_matrix, 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(shader->loc_projection_matrix, 1, GL_FALSE, glm::value_ptr(projection));
    glUniform3fv(glGetUniformLocation(shader->program, "object_color"), 1, glm::value_ptr(color));
    glUniform1i(glGetUniformLocation(shader->program, "lit"), lit);
    meshes[mesh]->Render();
}

void SpaceExploration::DrawScene() {
    glm::ivec2 resolution = window->GetResolution();
    view = camera.GetViewMatrix();
    projection =
        glm::perspective(RADIANS(60), (float)resolution.x / resolution.y, 0.1f, 2 * skyRadius);

    DrawSky();
    DrawBodies();
    DrawAsteroids();

    if (mode == Piloting) {
        glm::mat4 model = glm::translate(glm::mat4(1), shipPosition);
        DrawShip(glm::rotate(model, shipYaw, glm::vec3(0, 1, 0)), playerBodyColor);
    }
    for (const Mover &ship : ships) {
        glm::mat4 model = glm::translate(glm::mat4(1), ship.position);
        model = glm::rotate(model, YawOf(ship.velocity), glm::vec3(0, 1, 0));
        DrawShip(glm::scale(model, glm::vec3(Shrink(ship))), enemyBodyColor);
    }

    Shader *shader = shaders["Color"];
    for (const Projectile &projectile : projectiles) {
        DrawMesh("sphere", shader, Place(projectile.position, projectileRadius), projectileColor,
                 false);
    }
    for (const Particle &particle : particles) {
        DrawMesh("box", shader,
                 Place(particle.position, particle.size * particle.life / particle.maxLife),
                 particle.color);
    }
}

void SpaceExploration::DrawSky() {
    Shader *shader = shaders["Sky"];
    shader->Use();
    glUniform3fv(glGetUniformLocation(shader->program, "sky_center"), 1,
                 glm::value_ptr(camera.position));

    // Without depth writes everything drawn afterwards covers the sky, however close it is.
    glDepthMask(GL_FALSE);
    DrawMesh("sphere", shader, Place(camera.position, skyRadius), glm::vec3(0), false);
    glDepthMask(GL_TRUE);
}

void SpaceExploration::DrawBodies() {
    for (const Body &body : bodies) {
        glm::mat4 model = glm::translate(glm::mat4(1), body.position);
        if (body.hasRing) {
            glm::mat4 ring = glm::rotate(model, ringTilt, glm::vec3(1, 0, 0));
            DrawMesh("ring", shaders["Color"], glm::scale(ring, glm::vec3(body.radius)), ringColor,
                     false);
        }
        model = glm::rotate(model, body.spin, glm::vec3(0, 1, 0));
        model = glm::scale(model, glm::vec3(body.radius));

        if (body.pattern < 0) {
            // The sun is the light source, so it is not shaded.
            DrawMesh("sphere", shaders["Color"], model, body.color, body.parent >= 0);
            continue;
        }
        const PlanetPattern &pattern = planetPatterns[body.pattern];
        Shader *shader = shaders["Planet"];
        shader->Use();
        glUniform1i(glGetUniformLocation(shader->program, "pattern"), body.pattern);
        glUniform1f(glGetUniformLocation(shader->program, "noise_frequency"), pattern.frequency);
        glUniform3fv(glGetUniformLocation(shader->program, "noise_offset"), 1,
                     glm::value_ptr(pattern.offset));
        DrawMesh("sphere", shader, model, body.color);
    }
}

void SpaceExploration::DrawAsteroids() {
    Shader *shader = shaders["Asteroid"];
    for (const Asteroid &asteroid : asteroids) {
        const AsteroidShape &shape = asteroidShapes[asteroid.shape];
        shader->Use();
        glUniform1f(glGetUniformLocation(shader->program, "amplitude"), shape.amplitude);
        glUniform1f(glGetUniformLocation(shader->program, "noise_frequency"), shape.frequency);
        glUniform3fv(glGetUniformLocation(shader->program, "noise_offset"), 1,
                     glm::value_ptr(shape.offset));
        DrawMesh("asteroid", shader, Place(asteroid.position, asteroid.scale * Shrink(asteroid)),
                 asteroid.color);
    }
}

void SpaceExploration::DrawShip(const glm::mat4 &model, const glm::vec3 &bodyColor) {
    Shader *shader = shaders["Color"];
    DrawMesh("box", shader, glm::scale(model, glm::vec3(1, 0.6f, 2.4f)), bodyColor);

    glm::mat4 cockpit = glm::translate(model, glm::vec3(0, 0.3f, -0.3f));
    DrawMesh("hemisphere", shader, glm::scale(cockpit, glm::vec3(0.4f, 0.35f, 0.6f)),
             cockpitColor);

    for (float side : {-1.0f, 1.0f}) {
        // The cone points along +Z, so it is turned around to put its base at the back.
        glm::mat4 thruster = glm::translate(model, glm::vec3(0.3f * side, 0, 1.6f));
        thruster = glm::rotate(thruster, pi, glm::vec3(0, 1, 0));
        DrawMesh("cone", shader, glm::scale(thruster, glm::vec3(0.25f, 0.25f, 0.8f)),
                 thrusterColor);

        // Half a turn around OZ mirrors the right wing onto the left side.
        glm::mat4 wing = glm::translate(model, glm::vec3(0.5f * side, 0, 0.2f));
        if (side < 0) {
            wing = glm::rotate(wing, pi, glm::vec3(0, 0, 1));
        }
        DrawMesh("prism", shader, glm::scale(wing, glm::vec3(1.6f, 0.12f, 0.8f)), wingColor);
    }
}

void SpaceExploration::DrawHud() {
    glm::ivec2 resolution = window->GetResolution();
    view = glm::mat4(1);
    projection = glm::ortho(0.0f, (float)resolution.x, 0.0f, (float)resolution.y);
    glDisable(GL_DEPTH_TEST);

    Shader *shader = shaders["Color"];
    glm::mat4 corner = glm::translate(
        glm::mat4(1), glm::vec3(barMargin, resolution.y - barMargin - barSize.y, 0));
    DrawMesh("rect", shader, glm::scale(corner, glm::vec3(barSize, 1)), barBackColor, false);

    float fill = max(0, durability) / (float)maxDurability;
    if (fill > 0) {
        DrawMesh("rect", shader, glm::scale(corner, glm::vec3(fill * barSize.x, barSize.y, 1)),
                 glm::mix(barEmptyColor, barFullColor, fill), false);
    }
    glEnable(GL_DEPTH_TEST);
}
