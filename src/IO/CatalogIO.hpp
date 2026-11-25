#pragma once

#include "Map/Catalog.hpp"

#include <optional>
#include <filesystem>
#include <vector>

namespace CatalogIO {
	std::optional<std::filesystem::path> FindCatalogPath(const std::filesystem::path& gridmap);
	CatalogData LoadCatalogData(const std::filesystem::path& path, std::vector<std::string>& warnings);
}
