#pragma once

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