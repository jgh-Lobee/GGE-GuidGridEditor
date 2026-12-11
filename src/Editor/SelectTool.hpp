#pragma once

// Selection Tool. A click picks top instance. A drag selects by rectangle
// 선택 도구. 클릭 시 가장 위에 있는 셀을 선택. 드래그 시 사각형 범위 내 모든 셀 선택

#include "EditorState.hpp"
#include "Map/Document.hpp"
#include "Camera/Camera.hpp"
#include "LayerPicking.hpp"

#include <glm/glm.hpp>
#include <Input/input.hpp>
#include <SDL3/SDL.h>

struct SelectTool {
	void Update(int w, int h, bool uiWantsMouse, const InputManager& input, EditorState& editor, const Document& doc, const Camera& camera) {
		if (editor.tool != Tool::Select) return;
		
		bool pressed = input.IsMousePressed(SDL_BUTTON_LEFT);

		if (!pressed) {
			if (dragging) {
				EndDragging(doc, editor);
			}

			dragging = false;
			return;
		}

		if (!dragging) {
			if (uiWantsMouse) return;
			start = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));
			dragging = true;
		}

		glm::ivec2 next = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));

		if (next != current || !count) {
			current = next;

			int n = 0;
			for (const auto& [layer, idx] : Pick(doc, editor)) {
				n += (int)idx.size();
			}

			count = n;
		}
	}

	std::optional<CellRect> Marquee() const {
		if (!dragging) return std::nullopt;

		return CellRect::GetCellRect(start, current);
	}

	std::optional<int> PendingCount() const {
		if (!dragging) return std::nullopt;

		return count;
	}

private:
	bool dragging = false;

	glm::ivec2 start{ 0 };
	glm::ivec2 current{ 0 };

	std::optional<int> count;

	void EndDragging(const Document& doc, EditorState& editor) {
		std::map<int, std::vector<int>> m = Pick(doc, editor);

		count.reset();

		// add cells when shift key pressed
		// replace selects when it's not
		bool shift = SDL_GetModState() & SDL_KMOD_SHIFT;

		if (shift) {
			editor.selection.Add(m);
		}
		else {
			editor.selection.Replace(std::move(m));
		}
	}

	std::map<int, std::vector<int>> Pick(const Document& doc, const EditorState& editor) const {
		std::vector<int> layers = LayerPicking::SearchLayers(doc, editor);
		std::map<int, std::vector<int>> m;

		if (start == current) {
			for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
				int i = doc.FindInstance(*it, current);
				if (i >= 0) {
					m[*it] = { i };
					break;
				}
			}
		}
		else {
			CellRect r = CellRect::GetCellRect(start, current);

			for (int l : layers) {
				auto v = doc.FindInstanceInRange(l, r);
				if (!v.empty()) m[l] = std::move(v);
			}
		}

		return m;
	}
};