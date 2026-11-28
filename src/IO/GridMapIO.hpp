#pragma once

#include "Map/GridMap.hpp"
#include "GridParams.hpp"

#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <array>


namespace GridMapIO {
	void SaveGridmap(const std::filesystem::path& path, const GridMap& map, const nlohmann::ordered_json& source);
	GridMap LoadGridMap(const std::filesystem::path& path, nlohmann::ordered_json& source);
	nlohmann::ordered_json NewSource(const GridParams& params);

}