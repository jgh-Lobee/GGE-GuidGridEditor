#pragma once

// Ghost cells while a selection is dragged, and detect overlap
// 셀 이동 시 화면에 그리는 잔상 구조체. 셀 겹침 여부 확인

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