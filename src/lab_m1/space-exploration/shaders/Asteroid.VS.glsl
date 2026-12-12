#version 330

layout(location = 0) in vec3 v_position;
layout(location = 1) in vec3 v_normal;

uniform mat4 Model;
uniform mat4 View;
uniform mat4 Projection;

uniform float amplitude;
uniform float noise_frequency;
uniform vec3 noise_offset;

out vec3 world_position;
out vec3 world_normal;

// Same value noise as in Planet.FS.glsl.
float hash(vec3 p)
{
    return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453);
}

float noise(vec3 p)
{
    vec3 i = floor(p);
    vec3 f = fract(p);
    vec3 u = f * f * (3 - 2 * f);
    return mix(mix(mix(hash(i + vec3(0, 0, 0)), hash(i + vec3(1, 0, 0)), u.x),
                   mix(hash(i + vec3(0, 1, 0)), hash(i + vec3(1, 1, 0)), u.x), u.y),
               mix(mix(hash(i + vec3(0, 0, 1)), hash(i + vec3(1, 0, 1)), u.x),
                   mix(hash(i + vec3(0, 1, 1)), hash(i + vec3(1, 1, 1)), u.x), u.y), u.z);
}

void main()
{
    // Mapped to [-1, 1] so the surface sinks in some places and bulges out in others, never
    // farther than amplitude from the unit sphere.
    float f = 2 * noise(noise_frequency * v_position + noise_offset) - 1;
    vec3 displaced = v_position + amplitude * f * v_normal;

    world_position = vec3(Model * vec4(displaced, 1));
    world_normal = normalize(transpose(inverse(mat3(Model))) * v_normal);
    gl_Position = Projection * View * vec4(world_position, 1);
}
