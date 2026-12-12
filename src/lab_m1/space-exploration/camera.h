#pragma once

#include "utils/glm_utils.h"

namespace space {
class Camera {
public:
    void Set(const glm::vec3 &position, const glm::vec3 &center, const glm::vec3 &up) {
        this->position = position;
        forward = glm::normalize(center - position);
        right = glm::normalize(glm::cross(forward, up));
        this->up = glm::cross(right, forward);
    }

    void RotateOY(float angle) {
        glm::mat4 rotation = glm::rotate(glm::mat4(1), angle, glm::vec3(0, 1, 0));
        forward = glm::normalize(glm::vec3(rotation * glm::vec4(forward, 0)));
        right = glm::normalize(glm::vec3(rotation * glm::vec4(right, 0)));
        up = glm::cross(right, forward);
    }

    void RotateOX(float angle) {
        glm::mat4 rotation = glm::rotate(glm::mat4(1), angle, right);
        forward = glm::normalize(glm::vec3(rotation * glm::vec4(forward, 0)));
        up = glm::cross(right, forward);
    }

    glm::mat4 GetViewMatrix() const {
        return glm::lookAt(position, position + forward, up);
    }

    glm::vec3 position;
    glm::vec3 forward;
    glm::vec3 right;
    glm::vec3 up;
};
} // namespace space
