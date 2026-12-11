#include "CellRenderer.hpp"

#include "Render/Shader/Shader.hpp"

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

void CellRenderer::Draw(int width, int height, int selected, const Camera& camera, const GridMap& map, const GridSetting& grid, const Catalog& catalog, const CellOverlay& overlay, TextureCache& texture, bool thumbnails, bool outlines) {
	cells.clear();
	
	glm::mat4 vp = camera.ViewProjection(width, height);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glBindBuffer(GL_ARRAY_BUFFER, cellVbo);

	for (int i = 0; i < (int)map.layers.size(); ++i) {
		const Layer& l = map.layers[i];

		if (!l.visible || l.cells.empty()) continue;

		glm::vec2 span = ResolveFootprint(l, catalog, grid);

		float tint = 0;

		if (selected >= 0 && i != selected) tint = CellStyle::UNSELECTED_ALPHA;
		else tint = 1.f;

		glm::vec2 size{ 0 };
		GLuint tex = thumbnails ? GetSpriteId(l.asset, catalog, texture, grid, span, size) : 0;

		cells.clear();
		glm::vec4 color = l.color;
		color.a *= tint;

		if (!outlines && tex) color.a = 0.f;

		auto drawCells = [&](float alpha) {
			glBufferData(GL_ARRAY_BUFFER, cells.size() * sizeof(CellInstance), cells.data(), GL_STREAM_DRAW);

			if (tex) {
				DrawSprite(vp, grid, tex, size, glm::vec4(1, 1, 1, tint * alpha));
				DrawCell(vp, grid, 0.f);
			}
			else {
				DrawCell(vp, grid, 1.f);
			}
		};

		int hover = (overlay.eraseHover && overlay.eraseHover->first == i) ? overlay.eraseHover->second : -1;

		for (int n = 0; n < (int)l.cells.size(); ++n) {
			if (n == hover) continue;

			cells.push_back({ l.cells[n], span, color });
		}

		drawCells(1.f);

		if (hover >= 0 && hover < (int)l.cells.size()) {
			cells.clear();

			glm::vec4 c = color;
			c.a *= CellStyle::ERASE_HOVER_ALPHA;

			cells.push_back({ l.cells[hover], span, c });

			drawCells(CellStyle::ERASE_HOVER_ALPHA);
		}
	}

	if (overlay.selection) {
		cells.clear();

		const Selection& s = *overlay.selection;

		if (!s.IsEmpty()) {
			for (const auto& [layer, idx] : s.items) {
				if (layer < 0 || layer >= (int)map.layers.size()) continue;

				const Layer& l = map.layers[layer];

				glm::vec2 span = ResolveFootprint(l, catalog, grid);

				for (int n : idx) {
					if (n < 0 || n >= (int)l.cells.size()) continue;

					cells.push_back({ l.cells[n], span, CellStyle::SELECTION_COLOR });

				}
			}
		}

		glBufferData(GL_ARRAY_BUFFER, cells.size() * sizeof(CellInstance), cells.data(), GL_STREAM_DRAW);

		DrawCell(vp, grid, 0.f);
	}

	for (const auto& m : overlay.move) {
		cells.clear();

		for (int i = 0; i < (int)m.nextPos.size(); ++i) {
			glm::vec4 c = m.overlapped[i] ? CellStyle::BLOCKED_COLOR : m.color;
			c.a = CellStyle::PREVIEW_ALPHA;

			cells.push_back({ m.nextPos[i], m.span, c});
		}
		
		glBufferData(GL_ARRAY_BUFFER, cells.size() * sizeof(CellInstance), cells.data(), GL_STREAM_DRAW);

		glm::vec2 size{ 0 };
		GLuint tex = thumbnails ? GetSpriteId(m.asset, catalog, texture, grid, m.span, size) : 0;

		if (tex) {
			DrawSprite(vp, grid, tex, size, glm::vec4(1.f, 1.f, 1.f, CellStyle::PREVIEW_ALPHA));
			DrawCell(vp, grid, 0.f);
		}
		else {
			DrawCell(vp, grid, 1.f);
		}

	}
	if (overlay.marquee) {
		cells.clear();

		cells.push_back({ overlay.marquee->min, overlay.marquee->GetRectSize(), glm::vec4(1.f, 1.f, 1.f, 1.f) });

		glBufferData(GL_ARRAY_BUFFER, cells.size() * sizeof(CellInstance), cells.data(), GL_STREAM_DRAW);

		DrawCell(vp, grid, 0.f);
	}

	if (overlay.preview) {
		const PlacePreview& p = *overlay.preview;

		glm::vec2 size{ 0 };
		GLuint tex = thumbnails ? GetSpriteId(p.asset, catalog, texture, grid, p.span, size) : 0;

		for (bool blocked : { false, true }) {
			cells.clear();

			glm::vec4 color = blocked ? CellStyle::BLOCKED_COLOR : p.color;

			for (int i = 0; i < (int)p.cells.size() && i < (int)p.blocked.size(); ++i) {
				if (p.blocked[i] == blocked) cells.push_back({ p.cells[i], p.span, color });
			}

			if (cells.empty()) continue;

			glBufferData(GL_ARRAY_BUFFER, cells.size() * sizeof(CellInstance), cells.data(), GL_STREAM_DRAW);

			if (tex) {
				glm::vec4 tint = blocked ? CellStyle::BLOCKED_COLOR : glm::vec4(1.f, 1.f, 1.f, CellStyle::PREVIEW_ALPHA);
				DrawSprite(vp, grid, tex, size, tint);
				DrawCell(vp, grid, 0.f);
			}
			else {
				DrawCell(vp, grid, 1.f);
			}
		}
	}
}
