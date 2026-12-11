#pragma once

// Draws all about cells
// 셀 관련된 모든 내용을 화면에 그림

#include <glm/glm.hpp>
#include <glad/glad.h>
#include <vector>
#include <cstddef>
#include <optional>

#include "Camera/Camera.hpp"
#include "Map/GridMap.hpp"
#include "Map/Catalog.hpp"
#include "Editor/PlacePreview.hpp"
#include "Render/TextureCache.hpp"
#include "Editor/CellOverlay.hpp"
#include "Render/CellStyle.hpp"


struct CellInstance {
	glm::vec2 cell;
	glm::vec2 span;
	glm::vec4 color;
};

class CellRenderer {
public:
	CellRenderer();
	~CellRenderer();

	CellRenderer(const CellRenderer&) = delete;
	CellRenderer& operator =(const CellRenderer&) = delete;

	void Draw(int width, int height, int selected, const Camera& camera, const GridMap& map, const GridSetting& grid, const Catalog& catalog, const CellOverlay& overlay, TextureCache& texture, bool thumbnails, bool outlines);

private:
	GLuint program = 0, vao = 0, cellVbo = 0;
	GLint locProj = -1, locCellSize = -1, locCellGap = -1, locFill = -1;

	GLuint spriteProgram = 0, spriteVao = 0;
	GLint locSpriteProj = -1, locStride = -1, locSize = -1, locTint = -1, locTex = -1;
	std::vector<CellInstance> cells;

	GLuint GetSpriteId(const AssetRef& asset, const Catalog& catalog, TextureCache& texture, const GridSetting& grid, glm::vec2 span, glm::vec2& outSize);
	void DrawSprite(const glm::mat4& vp, const GridSetting& grid, GLuint tex, glm::vec2 size, glm::vec4 tint);
	void DrawCell(const glm::mat4& vp, const GridSetting& grid, float fill);
};