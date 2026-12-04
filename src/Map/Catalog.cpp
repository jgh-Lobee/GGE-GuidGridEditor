#include "Catalog.hpp"

void Catalog::Load(CatalogData _data)
{
	std::string key;

	data = std::move(_data);
	index.clear();
	index.reserve(data.assets.size());

	for (size_t i = 0; i < data.assets.size(); ++i) {
		const CatalogEntry& ce = data.assets[i];

		key = ce.guid + ":" + std::to_string(ce.localId);

		index[key] = i;
	}
}

const CatalogEntry* Catalog::Find(const AssetRef& asset) const
{
	auto it = index.find(asset.guid + ":" + std::to_string(asset.localId));
	if (it == index.end()) return nullptr;

	return &data.assets[it->second];
}

int Catalog::IndexOf(const AssetRef& asset) const
{
	auto it = index.find(asset.guid + ":" + std::to_string(asset.localId));
	return (it == index.end()) ? -1 : (int)it->second;
}

glm::ivec2 ResolveFootprint(const Layer& layer, const Catalog& catalog, const GridSetting& grid)
{
	if (layer.footprint.x > 0) return layer.footprint;

	const CatalogEntry* ce = catalog.Find(layer.asset);

	if (!ce || ce->pixelSize.x == 0 || ce->pixelsPerUnit <= 0) {
		return { 1, 1 };
	}

	glm::vec2 cells = glm::vec2(ce->pixelSize) / glm::vec2(ce->pixelsPerUnit) / glm::vec2(grid.cellSize);

	return glm::max(glm::ivec2(glm::ceil(cells - 0.0001f)), glm::ivec2(1));
}

