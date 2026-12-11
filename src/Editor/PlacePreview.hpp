#pragma once

// The cell preview in Draw Tool. One cell under the mouse, or every cell of a rectangle while dragging
// 그리기 도구 중 표시되는 셀. 마우스 아래 한 칸, 또는 사각형을 드래그하는 중 사각형 안의 모든 셀

#include <glm/glm.hpp>
#include <vector>

#include "Map/GridMap.hpp"

struct PlacePreview {
	std::vector<glm::ivec2> cells;
	std::vector<bool> blocked; // same size as cells
	glm::vec2 span;
	glm::vec4 color; // outline, or when there's no sprite
	AssetRef asset; // when renderer looking for sprite
};
