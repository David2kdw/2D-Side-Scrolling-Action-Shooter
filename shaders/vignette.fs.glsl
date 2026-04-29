#version 330

uniform sampler2D screen_texture;
uniform float time;
uniform float darken_screen_factor;
uniform float vignette_factor;

in vec2 texcoord;

layout(location = 0) out vec4 color;

vec4 vignette(vec4 in_color)
{
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	// TODO A1: HANDLE THE VIGNETTE EFFECT HERE
	// !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
	if (vignette_factor <= 0) {
		return in_color;
	}
	vec2 offset_from_center  = texcoord - vec2(0.5, 0.5);
	float distance_to_center  = length(offset_from_center );
	float weight = smoothstep(0.3, 0.7, distance_to_center);
	float strength = weight * vignette_factor;
	vec3 red = vec3(1.0, 0.0, 0.0);
	in_color.rgb = mix(in_color.rgb, red, strength);
	return in_color;
}

// darken the screen, i.e., fade to black
vec4 fade_color(vec4 in_color)
{
	if (darken_screen_factor > 0)
	in_color -= darken_screen_factor * vec4(0.8, 0.8, 0.8, 0);
	return in_color;
}

void main()
{
	vec4 in_color = texture(screen_texture, texcoord);
	in_color = vignette(in_color);
	color = fade_color(in_color);
}