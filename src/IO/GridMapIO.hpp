#pragma once

// Reads and write '.gridmap' files.
// '.gridmap' 형식의 파일을 읽고 작성

#include "Map/GridMap.hpp"
#include "GridParams.hpp"

#include <filesystem>
#include <nlohmann/json.hpp>
#include <array>

namespace GridMapIO {
	constexpr int MAX_FOOTPRINT = 256;
	constexpr int MAX_CELL_COORD = 1000000;

	void SaveGridMap(const std::filesystem::path& path, const GridMap& map, const nlohmann::ordered_json& source);
	GridMap LoadGridMap(const std::filesystem::path& path, nlohmann::ordered_json& source);
	nlohmann::ordered_json NewSource(const GridParams& params);

}