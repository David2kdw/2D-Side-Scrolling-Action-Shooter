#version 330

in vec2 texcoord;

uniform vec3 fcolor;

layout(location = 0) out vec4 color;

float rect_sdf(vec2 p, vec2 half_extents)
{
    vec2 d = abs(p) - half_extents;
    return length(max(d, 0.0)) + min(max(d.x, d.y), 0.0);
}

void main()
{
    vec2 p = texcoord * 2.0 - 1.0;
    vec2 snapped = floor((p + 1.0) * 8.0) / 8.0 * 2.0 - 1.0;
    float sdf = rect_sdf(snapped, vec2(0.24, 0.42));

    float core = 1.0 - smoothstep(0.0, 0.035, sdf);
    float glow = 1.0 - smoothstep(0.0, 0.34, sdf);
    glow = pow(glow, 2.1);

    float vertical = 0.9 + 0.1 * (1.0 - abs(snapped.y));
    float shimmer = 0.985 + 0.015 * sin((snapped.x * 15.0) + (snapped.y * 9.0));
    float luminance = dot(fcolor, vec3(0.299, 0.587, 0.114));
    float white_mix = smoothstep(0.12, 0.85, luminance);

    vec3 core_color = mix(vec3(0.04, 0.04, 0.05), vec3(0.97, 0.97, 0.99), white_mix);
    vec3 glow_color = mix(vec3(0.72, 0.74, 0.78), vec3(1.00, 0.99, 0.96), white_mix);

    vec3 rgb = core_color * core + glow_color * glow * 0.62 * vertical * shimmer;
    float alpha = max(core * 0.9, glow * 0.42) * vertical;

    color = vec4(rgb, alpha);
}
