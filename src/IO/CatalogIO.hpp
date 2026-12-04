#pragma once

// Finds 'catalog.json' for a map and read it.
// 'catalog.json' 을 찾고 읽음

#include "Map/Catalog.hpp"

#include <optional>
#include <filesystem>
#include <vector>

namespace CatalogIO {
	std::optional<std::filesystem::path> FindCatalogPath(const std::filesystem::path& gridmap);
	CatalogData LoadCatalogData(const std::filesystem::path& path, std::vector<std::string>& warnings);

	std::string MissingReason(const std::filesystem::path& gridmap);
}
