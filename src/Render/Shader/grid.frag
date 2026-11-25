#version 330 core
out vec4 FragColor;

uniform vec2 u_Resolution;
uniform vec2 u_Offset;
uniform float u_Zoom;
uniform float u_GridSize;
uniform vec2 u_CellSize;
uniform vec2 u_CellGap;

void main(){
	vec2 worldPos = (gl_FragCoord.xy - u_Resolution * 0.5) / u_Zoom + u_Offset;

    vec2 stride = u_CellSize + u_CellGap;
    vec2 cell = floor(worldPos / stride);
    vec2 local = worldPos - cell * stride; // cell's bottom left 0 ~ stride
    vec2 px = fwidth(worldPos); // units at world in one pixel

    vec2 dist = min(abs(local), abs(local - u_CellSize)); // distance of point to point (bottom left = 0, top right = cellSize) in pixel
    dist = min(dist, abs(local - stride)); // next cell
    dist /= px;
    
    float line = min(dist.x, dist.y);

    float alpha = 1.0 - min(line, 1.0);

    bool isInGap = any(greaterThan(local, u_CellSize));

    vec2 axis = abs(worldPos) / px;

    if (min(axis.x, axis.y) < 1.5) {
        FragColor = vec4(0.8, 0.2, 0.2, 0.8);
    }
    else if (isInGap) {
        FragColor = vec4(0.0, 0.0, 0.0, 0.25);
    }
    else {
        FragColor = vec4(0.5, 0.5, 0.5, alpha * 0.4);
    }
}