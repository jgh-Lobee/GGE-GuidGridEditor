#pragma once

#include "Input/input.hpp"
#include "EditorState.hpp"
#include "Map/Document.hpp"
#include "Camera/Camera.hpp"
#include "MovePreview.hpp"

#include <map>
#include <vector>
#include <algorithm>

struct MovingTool {
	void Update(int w, int h, bool uiWantsMouse, const InputManager& input, EditorState& editor, Document& doc, const Camera& camera){
		if (editor.tool != Tool::Move) return;

		bool pressed = input.IsMousePressed(SDL_BUTTON_LEFT);

		if (!pressed) {
			if (dragging) End(doc);

			dragging = false;
			return;
		}

		if (!dragging) {
			if (uiWantsMouse) return;
			start = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));
			Begin(editor);

			if (targets.empty()) return;

			dragging = true;
		}

		current = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));

	}

	std::vector<MovePreview> MovingCell(const Document& doc) const {
		if (!dragging) return {};

		std::vector<MovePreview> mps;

		glm::ivec2 offset = current - start;

		for (auto& [layer, idx] : targets) {
			if (layer < 0 || layer >= (int)doc.map.layers.size()) continue;

			const Layer& l = doc.map.layers[layer];

			MovePreview mp;
			mp.asset = l.asset;
			mp.span = ResolveFootprint(l, doc.catalog, doc.map.grid);
			mp.color = l.color;

			for (int n : idx) {
				if (n < 0 || n >= (int)l.cells.size()) continue;
				glm::ivec2 pos = l.cells[n] + offset;

				mp.nextPos.push_back(pos);
				mp.overlapped.push_back(doc.OverlapOthers(layer, pos, idx));
			}

			mps.push_back(mp);
		}

		return mps;
	}

private:
	bool dragging = false;

	glm::ivec2 start{ 0 };
	glm::ivec2 current{ 0 };

	std::map<int, std::vector<int>> targets;

	void Begin(const EditorState& editor) {
		targets = editor.selection.items;
	}

	void End(Document& doc) {
		glm::ivec2 offset = current - start;

		if (offset == glm::ivec2{ 0 }) return;

		doc.BeginEdit();
		for (auto& [layer, idx] : targets) {
			doc.Move(layer, idx, offset);
		}

		doc.EndEdit();

		targets.clear();
	}
};