#version 330

in vec3 world_position;
in vec3 world_normal;

uniform vec3 object_color;
uniform int lit;

layout(location = 0) out vec4 out_color;

const float ambient = 0.4;

void main()
{
    if (lit == 0) {
        out_color = vec4(object_color, 1);
        return;
    }
    // The only light is the sun, which sits at the origin.
    vec3 L = normalize(-world_position);
    float diffuse = max(dot(normalize(world_normal), L), 0);
    out_color = vec4(object_color * (ambient + (1 - ambient) * diffuse), 1);
}
