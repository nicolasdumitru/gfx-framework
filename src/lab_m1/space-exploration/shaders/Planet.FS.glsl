#version 330

in vec3 world_position;
in vec3 world_normal;
in vec3 local_position;

// 0 for oceans and continents, 1 for desert.
uniform int pattern;
uniform float noise_frequency;
uniform vec3 noise_offset;

layout(location = 0) out vec4 out_color;

const float ambient = 0.4;
const float coast = 0.55;

// Value noise from The Book of Shaders: a pseudo-random value at every corner of the integer
// grid, blended across each cell with a smooth curve. Asteroid.VS.glsl has the same two functions.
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
    float n = noise(noise_frequency * local_position + noise_offset);

    vec3 color;
    if (pattern == 0) {
        if (n < coast) {
            color = mix(vec3(0.02, 0.1, 0.35), vec3(0.1, 0.35, 0.7), n / coast);
        } else {
            color = mix(vec3(0.2, 0.55, 0.15), vec3(0.45, 0.35, 0.2), (n - coast) / (1 - coast));
        }
    } else {
        color = mix(vec3(0.5, 0.2, 0.1), vec3(0.95, 0.8, 0.5), n);
    }

    // The only light is the sun, which sits at the origin.
    vec3 L = normalize(-world_position);
    float diffuse = max(dot(normalize(world_normal), L), 0);
    out_color = vec4(color * (ambient + (1 - ambient) * diffuse), 1);
}
