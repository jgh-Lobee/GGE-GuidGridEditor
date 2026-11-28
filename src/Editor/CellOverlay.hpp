#pragma once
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