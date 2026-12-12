#include "lab_m1/space-exploration/meshes.h"

#include <cmath>
#include <vector>

#include "core/engine.h"
#include "lab_m1/space-exploration/scene.h"
#include "utils/gl_utils.h"

namespace {
// The shaders take the colour from a uniform, so every vertex carries the same one.
const glm::vec3 white(1);

struct Builder {
    std::vector<VertexFormat> vertices;
    std::vector<unsigned int> indices;

    unsigned int Add(const glm::vec3 &position, const glm::vec3 &normal) {
        vertices.push_back(VertexFormat(position, white, normal));
        return (unsigned int)vertices.size() - 1;
    }

    void Triangle(const glm::vec3 &p0, const glm::vec3 &p1, const glm::vec3 &p2,
                  const glm::vec3 &normal) {
        indices.insert(indices.end(), {Add(p0, normal), Add(p1, normal), Add(p2, normal)});
    }

    void Quad(const glm::vec3 &p0, const glm::vec3 &p1, const glm::vec3 &p2, const glm::vec3 &p3,
              const glm::vec3 &normal) {
        Triangle(p0, p1, p2, normal);
        Triangle(p0, p2, p3, normal);
    }

    Mesh *Build(const std::string &name, GLenum mode = GL_TRIANGLES) {
        Mesh *mesh = new Mesh(name);
        mesh->SetDrawMode(mode);
        mesh->InitFromData(vertices, indices);
        return mesh;
    }
};
} // namespace

Mesh *space::CreateSphere(const std::string &name, int rings, int sectors, float maxTheta) {
    Builder builder;
    for (int i = 0; i <= rings; i += 1) {
        float theta = maxTheta * i / rings;
        for (int j = 0; j <= sectors; j += 1) {
            float phi = 2 * pi * j / sectors;
            glm::vec3 point(std::sin(theta) * std::cos(phi), std::cos(theta),
                            std::sin(theta) * std::sin(phi));
            builder.Add(point, point);
        }
    }

    // Next to a pole every vertex of the parallel is the pole itself, so one of the two
    // triangles of the quad would have no area.
    bool hasBottomPole = maxTheta >= pi;
    for (int i = 0; i < rings; i += 1) {
        for (int j = 0; j < sectors; j += 1) {
            unsigned int a = i * (sectors + 1) + j;
            unsigned int b = a + sectors + 1;
            if (i + 1 < rings || !hasBottomPole) {
                builder.indices.insert(builder.indices.end(), {a, b, b + 1});
            }
            if (i > 0) {
                builder.indices.insert(builder.indices.end(), {a, b + 1, a + 1});
            }
        }
    }
    return builder.Build(name);
}

Mesh *space::CreateBox(const std::string &name) {
    const glm::vec3 normals[6] = {
        glm::vec3(1, 0, 0),  glm::vec3(-1, 0, 0), glm::vec3(0, 1, 0),
        glm::vec3(0, -1, 0), glm::vec3(0, 0, 1),  glm::vec3(0, 0, -1),
    };
    Builder builder;
    for (const glm::vec3 &n : normals) {
        glm::vec3 u(n.z, n.x, n.y);
        glm::vec3 v = glm::cross(n, u);
        builder.Quad(0.5f * (n - u - v), 0.5f * (n + u - v), 0.5f * (n + u + v),
                     0.5f * (n - u + v), n);
    }
    return builder.Build(name);
}

Mesh *space::CreateCone(const std::string &name, int segments) {
    Builder builder;
    glm::vec3 apex(0, 0, 1);
    for (int i = 0; i < segments; i += 1) {
        float a0 = 2 * pi * i / segments;
        float a1 = 2 * pi * (i + 1) / segments;
        glm::vec3 p0(std::cos(a0), std::sin(a0), 0);
        glm::vec3 p1(std::cos(a1), std::sin(a1), 0);
        builder.Triangle(glm::vec3(0), p1, p0, glm::vec3(0, 0, -1));

        // With radius and height both 1, the side leans at 45 degrees.
        unsigned int s0 = builder.Add(p0, glm::normalize(p0 + apex));
        unsigned int s1 = builder.Add(p1, glm::normalize(p1 + apex));
        unsigned int top = builder.Add(apex, glm::normalize(0.5f * (p0 + p1) + apex));
        builder.indices.insert(builder.indices.end(), {s0, s1, top});
    }
    return builder.Build(name);
}

Mesh *space::CreatePrism(const std::string &name) {
    const glm::vec3 corners[3] = {glm::vec3(0, 0, -1), glm::vec3(0, 0, 1), glm::vec3(1, 0, 1)};
    const glm::vec3 sideNormals[3] = {glm::vec3(-1, 0, 0), glm::vec3(0, 0, 1),
                                      glm::normalize(glm::vec3(2, 0, -1))};
    glm::vec3 up(0, 0.5f, 0);

    Builder builder;
    builder.Triangle(corners[0] + up, corners[1] + up, corners[2] + up, glm::vec3(0, 1, 0));
    builder.Triangle(corners[0] - up, corners[2] - up, corners[1] - up, glm::vec3(0, -1, 0));
    for (int i = 0; i < 3; i += 1) {
        glm::vec3 from = corners[i];
        glm::vec3 to = corners[(i + 1) % 3];
        builder.Quad(from - up, to - up, to + up, from + up, sideNormals[i]);
    }
    return builder.Build(name);
}

Mesh *space::CreateRing(const std::string &name, float innerRadius, float outerRadius,
                        int segments) {
    Builder builder;
    glm::vec3 up(0, 1, 0);
    for (int i = 0; i <= segments; i += 1) {
        // The last pair is the first one again, which closes the band.
        float angle = 2 * pi * (i % segments) / segments;
        glm::vec3 direction(std::cos(angle), 0, std::sin(angle));
        builder.indices.push_back(builder.Add(outerRadius * direction, up));
        builder.indices.push_back(builder.Add(innerRadius * direction, up));
    }
    return builder.Build(name, GL_TRIANGLE_STRIP);
}

Mesh *space::CreateRect(const std::string &name) {
    Builder builder;
    builder.Quad(glm::vec3(0, 0, 0), glm::vec3(1, 0, 0), glm::vec3(1, 1, 0), glm::vec3(0, 1, 0),
                 glm::vec3(0, 0, 1));
    return builder.Build(name);
}
