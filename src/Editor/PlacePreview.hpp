#pragma once

#include <glm/glm.hpp>

#include "Map/GridMap.hpp"

struct PlacePreview {
	glm::vec2 cell;
	glm::vec2 span;
	glm::vec4 color; // outline, or when there's no sprite
	AssetRef asset; // when renderer looking for sprite
	bool blocked = false;
};