#pragma once

// Drawn over map but it's not map data. selection, move ghost, marquee, place preview.
// 화면에 그려지는 실제 데이터가 아닌 셀. 선택, 이동 잔상, 마키, 프리뷰

#include "Selection.hpp"
#include "MovePreview.hpp"
#include "Map/GridMap.hpp"
#include "PlacePreview.hpp"

#include <optional>

struct CellOverlay {
	const Selection* selection = nullptr;
	std::vector<MovePreview> move;
	std::optional<CellRect> marquee;
	std::optional<PlacePreview> preview;
};