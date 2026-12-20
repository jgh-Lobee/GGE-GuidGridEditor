#pragma once

#include "Camera/Camera.hpp"
#include "Render/RenderFBO.hpp"
#include "Render/CellRenderer/CellRenderer.hpp"
#include "Render/TextureCache.hpp"
#include "Map/Document.hpp"

#include <imgui.h>
#include <glm/glm.hpp>

struct NavigatorPanel {
	bool open = false;
	bool visible = false;
	bool hasCells = false;
	glm::ivec2 size{ 0 };
	Camera cam;
	RenderFBO render;

	void Render(const Document& doc, CellRenderer& cell, TextureCache& texture, bool thumbnails) {
		if (!open) return;

		auto bound = doc.GetCellBounds();
		hasCells = bound.has_value();

		if (!hasCells || !visible || size.x <= 0 || size.y <= 0) return;

		glm::vec2 min = bound->min;
		glm::vec2 max = bound->max;
		glm::vec2 fit = glm::vec2(size) / glm::max(max - min, glm::vec2(0.0001f));

		cam.offset = (min + max) * 0.5f;
		cam.zoom = glm::min(fit.x, fit.y) * 0.9f;

		render.Resize(size.x, size.y);

		if (!render.IsReady()) return;

		render.Bind();
		glClearColor(0.15f, 0.15f, 0.15f, 1.f);
		glClear(GL_COLOR_BUFFER_BIT);
		cell.Draw(size.x, size.y, -1, cam, doc.map, doc.map.grid, doc.catalog, CellOverlay(), texture, thumbnails, false);
		RenderFBO::Unbind();
	}

	void Draw(Camera& mainCam, int w, int h) {
		if (!open) return;

		ImGui::SetNextWindowSize(ImVec2(320, 200), ImGuiCond_FirstUseEver);

		visible = ImGui::Begin("Navigator", &open, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);

		if (visible) {
			ImVec2 avail = ImGui::GetContentRegionAvail();
			size = { (int)avail.x, (int)avail.y };

			if (!hasCells) {
				ImGui::TextDisabled("No Cells");
			}
			else if (size.x > 0 && size.y > 0 && render.IsReady()) {
				ImVec2 p0 = ImGui::GetCursorScreenPos();
				ImVec2 p1 = ImVec2(p0.x + avail.x, p0.y + avail.y);

				ImGui::InvisibleButton("##navigator", avail);

				if (ImGui::IsItemActive()) {
					ImVec2 mouse = ImGui::GetIO().MousePos;
					mainCam.CenterOn(cam.ScreenToWorld(glm::vec2(mouse.x - p0.x, mouse.y - p0.y), size.x, size.y));
				}

				ImDrawList* drawList = ImGui::GetWindowDrawList();
				drawList->AddImage((ImTextureID)(intptr_t)render.tex, p0, p1, ImVec2(0, 1), ImVec2(1, 0));

				glm::vec2 half = glm::vec2(w, h) * 0.5f / mainCam.zoom;
				ImVec2 a = ToPanel(mainCam.offset - half, p0);
				ImVec2 b = ToPanel(mainCam.offset + half, p0);

				drawList->PushClipRect(p0, p1, true);
				drawList->AddRect(ImVec2(a.x, b.y), ImVec2(b.x, a.y), IM_COL32(255, 255, 255, 230), 0.f, 0, 1.5f);
				drawList->PopClipRect();
			}
		}

		ImGui::End();
	}

	ImVec2 ToPanel(glm::vec2 world, ImVec2 p0) const {
		glm::vec2 s = (world - cam.offset) * cam.zoom + glm::vec2(size) * 0.5f;

		return ImVec2(p0.x + s.x, p0.y + size.y - s.y);
	}
};