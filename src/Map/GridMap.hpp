#pragma once

// Map data settings. grid, layer, cell. same reference to Unity package
// 맵 데이터 설정. 그리드, 레이어, 셀 관련. 유니티 패키지와 동일

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <cstdint>

enum class PivotMode {
	Bounds,
	Origin
};

enum class LayerKind {
	Tile,
	Object
};

struct AssetRef {
	std::string guid;
	int64_t localId = 0;
};

struct GridSetting {
	glm::vec3 cellSize{ 1, 1, 0 };
	glm::vec3 cellGap{ 0, 0, 0 };
	
	glm::vec2 Stride() const {
		return glm::vec2(cellSize) + glm::vec2(cellGap);
	}

	glm::ivec2 WorldToCell(glm::vec2 world) const {
		glm::vec2 half = glm::vec2(cellGap) * 0.5f;
		return glm::ivec2(glm::floor((world + half) / Stride()));
	}

	glm::vec2 CellCenter(glm::ivec2 c) const {
		return glm::vec2(c) * Stride() + glm::vec2(cellSize) * 0.5f;
	}

};

struct Layer {
	std::string id;
	LayerKind kind = LayerKind::Tile;
	AssetRef asset;
	glm::ivec2 footprint{ 0 };
	std::vector<glm::ivec2> cells;

	// Editor Only
	bool visible = true;
	glm::vec4 color = { 0.3f, 0.6f, 1.f, 1.f };
};

struct GridMap {
	int format = 2;
	GridSetting grid;
	glm::vec2 pivot{ 0 };
	PivotMode pivotMode = PivotMode::Bounds;
	glm::ivec2 originCell{ 0 };
	std::vector<Layer> layers;
};

struct CellRect {
	glm::ivec2 min{ 0 };
	glm::ivec2 max{ 0 };

	static CellRect GetCellRect(glm::ivec2 a, glm::ivec2 b) {
		return { glm::min(a, b), glm::max(a, b) };
	}

	glm::ivec2 GetRectSize() const {
		return max - min + 1;
	}
};

inline bool operator==(const AssetRef& a, const AssetRef& b) {
	return a.guid == b.guid && a.localId == b.localId;
}

inline int FindLayer(const GridMap& map, const AssetRef& asset) {
	for (int i = 0; i < (int)map.layers.size(); ++i) {
		if (map.layers[i].asset == asset) return i;
	}

	return -1;
}