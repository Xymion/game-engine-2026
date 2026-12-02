#version 460 core

layout (location = 0) out vec4 color;



uniform sampler2D texture0;
in vec2 tex_coords;

void main()
{
	color = texture(texture0, tex_coords);
}