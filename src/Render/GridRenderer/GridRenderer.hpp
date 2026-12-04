#pragma once

// Draws infinite grid on screen
// 화면에 무한 그리드를 그림

#include "Camera/Camera.hpp"
#include "Map/GridMap.hpp"

#include <glad/glad.h>
#include <string>

class GridRenderer {
public:
	GridRenderer();
	~GridRenderer();

	GridRenderer(const GridRenderer&) = delete;
	GridRenderer& operator =(const GridRenderer&) = delete;

	void Draw(int width, int height, const Camera& camera, const GridSetting& grid) const;

private:
	GLuint program = 0;
	GLuint vao = 0;
	GLint locResolution = -1;
	GLint locOffset = -1;
	GLint locZoom = -1;
	GLint locCellSize = -1;
	GLint locCellGap = -1;
};