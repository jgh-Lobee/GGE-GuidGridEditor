#pragma once

// Currently opened map and commands(undo/redo, edit, save, load, etc)
// 현재 열려있는 맵과 맵에서 사용하는 명령

#include "GridMap.hpp"
#include "Catalog.hpp"
#include "IO/GridParams.hpp"

#include <filesystem>
#include <vector>
#include <optional>
#include <glm/glm.hpp>
#include <nlohmann/json.hpp>

struct OverlapWarning {
	std::string text;
	std::optional<glm::ivec2> cell;
	int layer_1, layer_2;
};	

struct CellBounds {
	glm::vec2 min;
	glm::vec2 max;
};

struct Document {
	static constexpr int MAX_EDIT_STACK_COUNT = 100;
	static constexpr int MAX_OVERLAP_COUNT = 5000000;
	
	bool overlapCheckSkipped = false;

	int catalogVersion = 0;

	GridMap map;
	Catalog catalog;
	std::filesystem::path path; // if this empty, this map is not saved yet
	nlohmann::ordered_json source;

	std::vector<std::vector<Layer>> undoStack, redoStack;
	std::optional<std::vector<Layer>> pending;
	bool editChanged = false;
	int savedDepth = 0;

	bool dirty = false; // for saving
	bool catalogLoaded = false;

	std::vector<std::string> warnings;
	std::vector<OverlapWarning> overlapWarnings;
	std::vector<std::string> layerWarnings;


	void OpenFile(const std::filesystem::path& p);  
	std::optional<std::string> ReloadCatalog();

	int AddLayer(const CatalogEntry& ce);
	void MoveLayer(int from, int to);
	void RemoveLayer(int layer);
	void CheckLayerAssets();

	void ApplyGridParam(const GridParams& params);
	std::optional<glm::vec2> BoundsPivotCell() const;
	std::optional<CellBounds> GetCellBounds() const;

	bool IsInSpanArea(glm::ivec2 c, glm::ivec2 span, glm::ivec2 pos) const;
	bool Place (int layer, glm::ivec2 pos);
	bool Erase(int layer, glm::ivec2 pos);
	void EraseMany(int layer, std::vector<int> indices);
	bool CanPlace(const Layer& l, glm::ivec2 pos) const;
	std::vector<bool> CanPlaceMany(const Layer& l, const std::vector<glm::ivec2>& positions) const;
	void PlaceMany(int layer, const std::vector<glm::ivec2>& positions);

	void Move(int layer, const std::vector<int>& indices, glm::ivec2 offset);

	std::vector<bool> OverlapOthersMany(int layer, const std::vector<glm::ivec2>& positions, const std::vector<int>& ignore) const;

	void Save();
	void SaveAs(const std::filesystem::path& p);

	void BeginEdit();
	void EndEdit();
	bool Undo(int& layer);
	bool Redo(int& layer);
	bool CanUndo() const;
	bool CanRedo() const;

	void CheckOverlaps();

	int FindInstance(int layer, glm::ivec2 cell) const;
	std::vector<int> FindInstanceInRange(int layer, const CellRect& rect) const;

private:
	void LoadCatalog();

	static uint64_t CellPacking(glm::ivec2 c) {
		uint64_t x = static_cast<uint32_t>(c.x);
		uint64_t y = static_cast<uint32_t>(c.y);
		return (x << 32) | y;
	}

	struct OverlapInfo {
		glm::ivec2 firstCell;
		int count = 0;
	};
};