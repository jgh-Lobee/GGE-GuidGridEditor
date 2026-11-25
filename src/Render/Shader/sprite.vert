#version 330 core
layout(location = 0) in vec2 a_cell;

uniform mat4 u_proj;
uniform vec2 u_stride; // cellsize + cellgap
uniform vec2 u_size; // world size of sprite 

out vec2 out_uv;

void main() {
	vec2 corner = vec2(gl_VertexID % 2, gl_VertexID / 2);
	vec2 world = a_cell * u_stride + corner * u_size;
	gl_Position	= u_proj * vec4(world, 0.0, 1.0);
	out_uv = vec2(corner.x, 1.0 - corner.y); // flip y
}
