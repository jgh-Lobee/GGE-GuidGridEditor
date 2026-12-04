#pragma once

// Search Layers(current layer or all) and pick top-most instance cell.
// 현재 레이어 혹은 전체 레이어를 찾고 가장 위쪽에 올라온 것을 선택

#include "Map/Document.hpp"
#include "Editor/EditorState.hpp"

#include <vector>
#include <algorithm>
#include <utility>

struct LayerPicking {
	static std::vector<int> SearchLayers(const Document& doc, const EditorState& editor) {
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

	static std::optional<std::pair<int, int>> PickTop(const Document& doc, const EditorState& editor, glm::ivec2 cell) {
		std::vector<int> layers = SearchLayers(doc, editor);

		for (auto it = layers.rbegin(); it != layers.rend(); ++it) {
			int i = doc.FindInstance(*it, cell);
			if (i >= 0) return std::pair{ *it, i };
		}

		return std::nullopt;
	}
};