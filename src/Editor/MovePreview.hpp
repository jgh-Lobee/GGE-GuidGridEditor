#pragma once

#include "Map/GridMap.hpp"

#include <glm/glm.hpp>
#include <vector>

struct MovePreview {
	AssetRef asset;
	glm::vec2 span;
	glm::vec4 color;
	std::vector<glm::ivec2> nextPos; // normal pos + offset
	std::vector<bool> overlapped; // overlapped cells
};