#pragma once

// The cell preview under the mouse in Draw Tool
// 그리기 도구 중 마우스 아래에 표시되는 셀

#include <glm/glm.hpp>

#include "Map/GridMap.hpp"

struct PlacePreview {
	glm::vec2 cell;
	glm::vec2 span;
	glm::vec4 color; // outline, or when there's no sprite
	AssetRef asset; // when renderer looking for sprite
	bool blocked = false;
};