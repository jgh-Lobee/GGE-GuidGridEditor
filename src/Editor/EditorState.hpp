#pragma once

// Editor only states shared by tools and panels. current tool, selected layer, selected asset, thumbnail toggle, selection
// 에디터 내부에서 주고 받는 데이터. 현재 사용 중인 도구, 선택된 레이어, 선택된 에셋, 썸네일 토글, Selection

#include "Selection.hpp"

enum class Tool {
	Draw,
	Select,
	Move
};

struct EditorState {
	int selectedLayer = -1;
	int selectedAsset = -1;
	
	bool showThumbnails = true;

	Tool tool = Tool::Draw;
	Selection selection;
};