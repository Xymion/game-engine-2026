#version 460 core

layout (location = 0) out vec4 color;

uniform sampler2D texture0;
// Multiplied with the sampled texel. Untextured sprites sample a 1x1 white
// texture, so the result is simply the tint color (no shader branching).
uniform vec4 tint = vec4(1.0);
in vec2 tex_coords;

void main()
{
	color = texture(texture0, tex_coords) * tint;
}
