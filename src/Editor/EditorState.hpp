#pragma once

// Editor only states shared by tools and panels. current tool, selected layer, selected asset, view toggles(thumbnail, grid, layer outline), selection
// 에디터 내부에서 주고 받는 데이터. 현재 사용 중인 도구, 선택된 레이어, 선택된 에셋, 보기 토글(썸네일, 그리드, 레이어 외곽선), Selection

#include "Selection.hpp"

enum class Tool {
	Draw,
	Erase,
	Rect,
	RectFill,
	Select,
	Move
};

inline bool IsPaintTool(Tool t) {
	return t == Tool::Draw || t == Tool::Erase || t == Tool::Rect || t == Tool::RectFill;
}

struct EditorState {
	int selectedLayer = -1;
	int selectedAsset = -1;
	
	bool showThumbnails = true;
	bool showGrid = true;
	bool showOutlines = true;

	Tool tool = Tool::Draw;
	Selection selection;
};