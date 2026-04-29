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
    vec2 snapped = floor((p + 1.0) * 7.0) / 7.0 * 2.0 - 1.0;
    float sdf = rect_sdf(snapped, vec2(0.34, 0.34));

    float core = 1.0 - smoothstep(0.0, 0.02, sdf);
    float glow = 1.0 - smoothstep(0.0, 0.46, sdf);
    glow = pow(glow, 1.85);

    vec3 glow_color = mix(fcolor, vec3(1.0), 0.2);
    vec3 rgb = fcolor * core + glow_color * glow * 0.55;
    float alpha = max(core * 0.92, glow * 0.4);

    color = vec4(rgb, alpha);
}

