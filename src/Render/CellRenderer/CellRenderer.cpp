#include "CellRenderer.hpp"

#include "Render/Shader/Shader.h"

CellRenderer::CellRenderer()
{
	program = Shader::Load("Shader/cell.vert", "Shader/cell.frag");
	locProj = glGetUniformLocation(program, "u_proj");
	locCellSize = glGetUniformLocation(program, "u_cellSize");
	locCellGap = glGetUniformLocation(program, "u_cellGap");
	locFill = glGetUniformLocation(program, "u_fill");

	spriteProgram = Shader::Load("Shader/sprite.vert", "Shader/sprite.frag");
	locSpriteProj = glGetUniformLocation(spriteProgram, "u_proj");
	locStride = glGetUniformLocation(spriteProgram, "u_stride");
	locSize = glGetUniformLocation(spriteProgram, "u_size");
	locTint = glGetUniformLocation(spriteProgram, "u_tint");
	locTex = glGetUniformLocation(spriteProgram	, "u_tex");

	auto attribute = [](GLuint idx, GLint n, size_t next) {
		glEnableVertexAttribArray(idx);
		glVertexAttribPointer(idx, n, GL_FLOAT, GL_FALSE, sizeof(CellInstance), (void*)next);
		glVertexAttribDivisor(idx, 1);
	};

	glGenVertexArrays(1, &vao);
	glGenVertexArrays(1, &spriteVao);
	glGenBuffers(1, &cellVbo);

	glBindBuffer(GL_ARRAY_BUFFER, cellVbo);

	glBindVertexArray(vao);
	attribute(0, 2, offsetof(CellInstance, cell));
	attribute(1, 2, offsetof(CellInstance, span));
	attribute(2, 4, offsetof(CellInstance, color));
	
	glBindVertexArray(spriteVao);
	attribute(0, 2, offsetof(CellInstance, cell));

	glBindVertexArray(0);
}

CellRenderer::~CellRenderer()
{ 
	glDeleteVertexArrays(1, &vao);
	glDeleteBuffers(1, &cellVbo);
	glDeleteProgram(program);

	glDeleteVertexArrays(1, &spriteVao);
	glDeleteProgram(spriteProgram);
}

void CellRenderer::DrawSprite(const glm::mat4& vp, const GridSetting& grid, GLuint tex, glm::vec2 size, glm::vec4 tint)
{
	glUseProgram(spriteProgram);

	glUniformMatrix4fv(locSpriteProj, 1, GL_FALSE, glm::value_ptr(vp));
	glUniform2f(locSize, size.x, size.y);

	glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, tex);
	glUniform2f(locStride, grid.cellSize.x + grid.cellGap.x, grid.cellSize.y + grid.cellGap.y);
	glUniform1i(locTex, 0);
	glUniform4f(locTint, tint.x, tint.y, tint.z, tint.w);

	glBindVertexArray(spriteVao);
	glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)cells.size());

	glBindVertexArray(0);
}

void CellRenderer::DrawCell(const glm::mat4& vp, const GridSetting& grid, float fill)
{
	glUseProgram(program);

	glUniform1f(locFill, fill);
	glUniformMatrix4fv(locProj, 1, GL_FALSE, glm::value_ptr(vp));
	glUniform2f(locCellSize, grid.cellSize.x, grid.cellSize.y);
	glUniform2f(locCellGap, grid.cellGap.x, grid.cellGap.y);

	glBindVertexArray(vao);
	glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, (GLsizei)cells.size());

	glBindVertexArray(0);
}

GLuint CellRenderer::GetSpriteId(const AssetRef& asset, const Catalog& catalog, TextureCache& texture, const GridSetting& grid, glm::vec2 span, glm::vec2& outSize)
{
	const CatalogEntry* ce = catalog.Find(asset);

	if (!ce || ce->thumbnailSource != "sprite" || ce->thumbnail.empty() || ce->pixelSize.x <= 0 || ce->pixelsPerUnit <= 0) return 0;

	Texture t = texture.GetTexture(catalog.dir / ce->thumbnail);

	if (!t.id) return 0;

	glm::vec2 cs(grid.cellSize), cg(grid.cellGap);
	glm::vec2 area = span * cs + (span - 1.f) * cg;
	glm::vec2 stretch = area / (span * cs);
	outSize = (ce->pixelSize / ce->pixelsPerUnit) * stretch;

	return t.id;
}

void CellRenderer::Draw(int width, int height, int selected, const Camera& camera, const GridMap& map, const Catalog& catalog, const std::optional<PlacePreview>& preview, TextureCache& texture, bool thumbnails) {
	cells.clear();
	
	glm::mat4 vp = camera.ViewProjection(width, height);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glBindBuffer(GL_ARRAY_BUFFER, cellVbo);

	for (int i = 0; i < map.layers.size(); ++i) {
		const Layer& l = map.layers[i];

		if (!l.visible || l.cells.empty()) continue;

		glm::vec2 span = ResolveFootprint(l, catalog, map.grid);

		float tint = 0;

		if (selected >= 0 && i != selected) tint = 0.35f;
		else tint = 1.f;

		cells.clear();
		glm::vec4 color = l.color;
		color.a *= tint;

		for (const glm::ivec2& c : l.cells) {
			cells.push_back({ c, span, color });
		}

		glBufferData(GL_ARRAY_BUFFER, cells.size() * sizeof(CellInstance), cells.data(), GL_STREAM_DRAW);

		glm::vec2 size{ 0 };
		GLuint tex = thumbnails ? GetSpriteId(l.asset, catalog, texture, map.grid, span, size) : 0;

		if (tex) {
			DrawSprite(vp, map.grid, tex, size, glm::vec4(1, 1, 1, tint));
			DrawCell(vp, map.grid, 0.f);
		}
		else {
			DrawCell(vp, map.grid, 1.f);
		}
	}

	if (preview) {
		cells.clear();
		cells.push_back({ preview->cell, preview->span, preview->color });
		glBufferData(GL_ARRAY_BUFFER, cells.size() * sizeof(CellInstance), cells.data(), GL_STREAM_DRAW);

		glm::vec2 size{ 0 };
		GLuint tex = thumbnails ? GetSpriteId(preview->asset, catalog, texture, map.grid, preview->span, size) : 0;

		if (tex) {
			glm::vec4 tint = preview->blocked ? glm::vec4(1.f, 0.2f, 0.2f, 0.6f) : glm::vec4(1.f, 1.f, 1.f, 0.6f);
			DrawSprite(vp, map.grid, tex, size, tint);
			DrawCell(vp, map.grid, 0.f);
		}
		else {
			DrawCell(vp, map.grid, 1.f);
		}
	}
}
