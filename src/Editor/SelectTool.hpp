#pragma once

#include "EditorState.hpp"
#include "Map/Document.hpp"
#include "Camera/Camera.hpp"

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

		current = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));
	}

	std::optional<CellRect> Marquee() const {
		if (!dragging) return std::nullopt;

		return CellRect::GetCellRect(start, current);
	}

	std::vector<int> SearchLayers(const Document& doc, const EditorState& editor) const {
		std::vector<int> ls;

		if (editor.selectedLayer < 0) {
			for (int i = 0; i < (int)doc.map.layers.size(); ++i) {
				ls.push_back(i);
			}
		}
		else {
			ls.push_back(editor.selectedLayer);
		}

		return ls;
	}
	
private:
	bool dragging = false;
	
	glm::ivec2 start{ 0 };
	glm::ivec2 current{ 0 };

	void EndDragging(const Document& doc, EditorState& editor) {
		std::vector<int> layers = SearchLayers(doc, editor);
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
};