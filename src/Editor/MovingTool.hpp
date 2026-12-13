#pragma once

// Move Tool. A press picks the instance under mouse(or keep the selection), dragging shows ghost
// 이동 도구. 마우스 아래 셀 혹은 선택된 셀들을 드래그로 움직이고 잔상을 보여줌.

#include "Input/input.hpp"
#include "EditorState.hpp"
#include "Map/Document.hpp"
#include "Camera/Camera.hpp"
#include "MovePreview.hpp"
#include "Editor/LayerPicking.hpp"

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
			handled = false;
			return;
		}

		if (!dragging) {
			if (handled) return;
			handled = true;

			if (uiWantsMouse) return;
			start = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));
			Begin(editor, doc);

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
			}

			mp.overlapped = doc.OverlapOthersMany(layer, mp.nextPos, idx);

			mps.push_back(mp);
		}	

		return mps;
	}

private:
	bool dragging = false;
	bool handled = false;

	glm::ivec2 start{ 0 };
	glm::ivec2 current{ 0 };

	std::map<int, std::vector<int>> targets;

	void Begin(EditorState& editor, const Document& doc) {
		targets.clear();

		auto hit = LayerPicking::PickTop(doc, editor, start);
		if (!hit) return;

		auto [layer, i] = *hit;

		if (!editor.selection.Contains(layer, i)) {
			editor.selection.Replace({ { layer, { i } } });
		}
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