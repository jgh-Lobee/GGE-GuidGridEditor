#include "GridRenderer.hpp"
#include "Render/Shader/Shader.hpp"
#include "Camera/Camera.hpp"

#include <glad/glad.h>

GridRenderer::GridRenderer()
{
	program = Shader::Load("Shader/grid.vert", "Shader/grid.frag");
	glGenVertexArrays(1, &vao);

	locResolution = glGetUniformLocation(program, "u_Resolution");
	locOffset = glGetUniformLocation(program, "u_Offset");
	locZoom = glGetUniformLocation(program, "u_Zoom");
	locCellSize = glGetUniformLocation(program, "u_CellSize");
	locCellGap = glGetUniformLocation(program, "u_CellGap");
}

GridRenderer::~GridRenderer()
{
	glDeleteVertexArrays(1, &vao);
	glDeleteProgram(program);
}

void GridRenderer::Draw(int width, int height, const Camera& camera, const GridSetting& grid) const
{
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glUseProgram(program);
	glUniform2f(locResolution, (float)width, (float)height);
	glUniform2f(locOffset, camera.offset.x, camera.offset.y);
	glUniform2f(locCellSize, grid.cellSize.x, grid.cellSize.y);
	glUniform2f(locCellGap, grid.cellGap.x, grid.cellGap.y);
	glUniform1f(locZoom, camera.zoom);
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLES, 0, 3);

}
