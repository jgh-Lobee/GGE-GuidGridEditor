#version 330 core

in vec4 out_color;
in vec2 out_local;
flat in vec2 out_size;

uniform vec2 u_cellSize;
uniform float u_fill;

out vec4 fragColor;
	
void main(){
	vec2 px = fwidth(out_local);
	vec2 edge = min(out_local, out_size - out_local) / px;
	bool border = min(edge.x, edge.y) < 1.5;
	bool base = all(lessThan(out_local, u_cellSize));

	float a = border ? 0.9 : (base ? 0.7 : 0.25) * u_fill;

	fragColor = vec4(out_color.rgb, out_color.a * a);
}