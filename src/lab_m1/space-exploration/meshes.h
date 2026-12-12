#pragma once

#include <string>

#include "core/gpu/mesh.h"

// All meshes are centered on the origin unless noted otherwise.
namespace space {
// Radius 1. Parallels go from the top pole (theta = 0) down to maxTheta, so pi gives a full
// sphere and pi / 2 the upper half.
Mesh *CreateSphere(const std::string &name, int rings, int sectors, float maxTheta);

// Side length 1.
Mesh *CreateBox(const std::string &name);

// Base of radius 1 in the z = 0 plane, apex at (0, 0, 1).
Mesh *CreateCone(const std::string &name, int segments);

// Triangle (0, 0, -1), (0, 0, 1), (1, 0, 1) extruded from y = -0.5 to y = 0.5.
Mesh *CreatePrism(const std::string &name);

// Flat band in the XOZ plane between two circles, drawn as one triangle strip.
Mesh *CreateRing(const std::string &name, float innerRadius, float outerRadius, int segments);

// Unit square in the XOY plane with its bottom-left corner at the origin.
Mesh *CreateRect(const std::string &name);
} // namespace space
