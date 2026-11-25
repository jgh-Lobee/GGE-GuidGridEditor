#version 330 core

in vec2 out_uv;
uniform sampler2D u_tex;
uniform vec4 u_tint;
out vec4 out_fragColor;

void main(){
	vec4 c = texture(u_tex, out_uv) * u_tint;
	if (c.a <= 0.0) discard;
	out_fragColor = c;	
}
