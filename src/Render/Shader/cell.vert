#version 330 core

layout(location = 0) in vec2 a_cell;
layout(location = 1) in vec2 a_span; // covering cells amount
layout(location = 2) in vec4 a_color;

uniform mat4 u_proj;
uniform vec2 u_cellSize;
uniform vec2 u_cellGap;

out vec4 out_color;
out vec2 out_local;
flat out vec2 out_size;

void main(){
	vec2 corner = vec2(gl_VertexID % 2, gl_VertexID / 2);

	vec2 stride = u_cellSize + u_cellGap;
	vec2 size = a_span * u_cellSize + (a_span - 1.0) * u_cellGap;
	vec2 world = a_cell * stride + corner * size;

	gl_Position = u_proj * vec4(world, 0.0, 1.0);
	out_color = a_color;
	out_local = corner * size;
	out_size = size;
}