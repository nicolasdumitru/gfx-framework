#version 330

in vec3 world_position;

uniform vec3 sky_center;

layout(location = 0) out vec4 out_color;

const vec3 bottom_color = vec3(0.0, 0.0, 0.02);
const vec3 top_color = vec3(0.12, 0.08, 0.3);

void main()
{
    vec3 D = normalize(world_position - sky_center);
    float t = (D.y + 1) / 2;
    out_color = vec4(mix(bottom_color, top_color, t), 1);
}
