#pragma once

#include "Map/GridMap.hpp"

#include <fstream>
#include <filesystem>
#include <nlohmann/json.hpp>
#include <array>


namespace GridMapIO {
	void SaveGridmap(const std::filesystem::path& path, const GridMap& map, const nlohmann::ordered_json& source);
	GridMap LoadGridMap(const std::filesystem::path& path, nlohmann::ordered_json& source);
	nlohmann::ordered_json NewSource(const std::array<double, 3>& cellSize = { 1.f, 1.f, 0.f }, const std::array<double, 3>& cellGap = { 0.f, 0.f, 0.f }, const std::array<double, 2>& pivot = { 0.f, 0.f });

}