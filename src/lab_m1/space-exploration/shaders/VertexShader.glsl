#version 330

layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

out vec3 world_position;
out vec3 world_normal;
out vec3 local_position;

void main()
{
    local_position = v_position;
    world_position = vec3(Model * vec4(v_position, 1));
    // The ship parts are scaled unevenly, which would tilt normals multiplied by Model itself.
    world_normal = normalize(transpose(inverse(mat3(Model))) * v_normal);
    gl_Position = Projection * View * vec4(world_position, 1);
}
