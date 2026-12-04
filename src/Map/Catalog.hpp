#pragma once

// Assets exported from Unity ('catalog.json')
// Unity에서 내보낸 'catalog.json' 파일 에셋

#include <glm/glm.hpp>
#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <filesystem>

#include "GridMap.hpp"

struct CatalogEntry {
	std::string guid;
	int64_t localId = 0;
	std::string name, type, placement, thumbnail;
	std::string thumbnailSource;
	float pixelsPerUnit = 100.f;
	glm::vec2 pixelSize{ 0 };
	glm::vec2 spritePivot{ 0.5f };
	
	bool Placeable() const { return !placement.empty(); }
};

struct CatalogData {
	int format = 1;
	std::string unityVersion;
	std::vector<CatalogEntry> assets;
};

struct Catalog {
	CatalogData data;
	std::unordered_map<std::string, size_t> index;
	std::filesystem::path dir; // directory of Catalog

	void Load(CatalogData data);
	const CatalogEntry* Find(const AssetRef& asset) const;
	int IndexOf(const AssetRef& asset) const;
};

glm::ivec2 ResolveFootprint(const Layer& layer, const Catalog& catalog, const GridSetting& grid);