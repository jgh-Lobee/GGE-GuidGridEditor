#include "Document.hpp"

#include "IO/GridMapIO.hpp"
#include "IO/CatalogIO.hpp"
#include "LayerColor.hpp"

#include <algorithm>
#include <iostream>
#include <unordered_map>
#include <map>
#include <unordered_set>

void Document::OpenFile(const std::filesystem::path& p)
{
	nlohmann::ordered_json loaded_s;
	GridMap loaded_g = GridMapIO::LoadGridMap(p, loaded_s);

	map = std::move(loaded_g);
	source = std::move(loaded_s);

	for (int i = 0; i < map.layers.size(); ++i) {
		map.layers[i].color = DefaultLayerColor(i);
	}

	catalog = {};
	catalogLoaded = false;

	warnings.clear();

	if (auto cp = CatalogIO::FindCatalogPath(p)) {
		try {
			catalog.Load(CatalogIO::LoadCatalogData(*cp, warnings));
			catalogLoaded = true;
		}
		catch(std::exception& e) {
			warnings.push_back(std::string("Catalog Load Failed: ") + e.what());
		}
	}
	else {
		warnings.push_back("catalog.json not found : footprints fall back to 1x1");
	}

	if (catalogLoaded) {
		for (const Layer& l : map.layers) {
			if (l.footprint.x == 0 && !catalog.Find(l.asset)) {
				warnings.push_back(l.id + ": asset not in catalog. shown as 1x1");
			}
		}
	}

	path = p;
	LoadCatalog();

	dirty = false;
	editChanged = false;

	undoStack.clear();
	redoStack.clear();
	pending.reset();
	savedDepth = 0;

	CheckOverlaps();
}

int Document::AddLayer(const CatalogEntry& ce) {
	std::string id = ce.name;

	for (int n = 2; std::any_of(map.layers.begin(), map.layers.end(), [&](const Layer& l) {
		return l.id == id;
		}); ++n) {
		id = ce.name + "_" + std::to_string(n);
	}

	Layer l;
	l.id = id;

	if (ce.placement == "grid") {
		l.kind = LayerKind::Tile;
	}
	else if (ce.placement == "object") {
		l.kind = LayerKind::Object;
	}
	else {
		throw std::runtime_error(ce.name + ": Unknown Placement " + ce.placement);
	}

	l.asset = { ce.guid, ce.localId };
	l.color = DefaultLayerColor((int)map.layers.size());

	map.layers.push_back(std::move(l));

	dirty = true;
	editChanged = true;
	return (int)map.layers.size() - 1;
}

bool Document::IsInSpanArea(glm::ivec2 c, glm::ivec2 span, glm::ivec2 pos) const {
	return pos.x >= c.x && pos.x < c.x + span.x 
		&& pos.y >= c.y && pos.y < c.y + span.y;
}

bool Document::Place(int layer, glm::ivec2 pos)
{
	if (layer < 0 || layer >= (int)map.layers.size()) return false;

	Layer& l = map.layers[layer];
	
	if (!CanPlace(l, pos)) return false;

	l.cells.push_back(pos);

	dirty = true;
	editChanged = true;
	return true;
}

bool Document::Erase(int layer, glm::ivec2 pos)
{
	if (layer < 0 || layer >= (int)map.layers.size()) return false;

	Layer& l = map.layers[layer];
	glm::vec2 span = ResolveFootprint(l, catalog, map.grid);

	auto it = std::find_if(l.cells.begin(), l.cells.end(), [&](glm::ivec2 c) {
		return IsInSpanArea(c, span, pos);
	});

	if (it == l.cells.end()) return false;

	l.cells.erase(it);

	dirty = true;
	editChanged = true;
	return true;
}

bool Document::CanPlace(const Layer& l, glm::ivec2 pos) const
{
	glm::ivec2 span = ResolveFootprint(l, catalog, map.grid);

	for (auto c : l.cells) {
		bool overlap = pos.x < c.x + span.x && c.x < pos.x + span.x
					&& pos.y < c.y + span.y && c.y < pos.y + span.y;
		if (overlap) return false;
	}

	return true;
}

void Document::Save()
{
	GridMapIO::SaveGridmap(path, map, source);
	
	savedDepth = (int)undoStack.size();

	dirty = false;
}

void Document::SaveAs(const std::filesystem::path& newPath)
{
	GridMapIO::SaveGridmap(newPath, map, source);

	auto oldCatalog = CatalogIO::FindCatalogPath(path);
	path = newPath;
	
	savedDepth = (int)undoStack.size();

	dirty = false;

	if (CatalogIO::FindCatalogPath(newPath) != oldCatalog) LoadCatalog();
}

void Document::BeginEdit()
{
	pending = map.layers;

	editChanged = false;
}

void Document::EndEdit()
{
	if (pending && editChanged) {
		if (undoStack.size() < savedDepth) {
			savedDepth = -1;
		}

		undoStack.push_back(std::move(*pending));

		if ((int)undoStack.size() > MAX_EDIT_STACK_COUNT) {
			undoStack.erase(undoStack.begin());
			if (savedDepth >= 0) savedDepth--;
		}

		redoStack.clear();
		CheckOverlaps();
	}

	pending.reset();
}

bool Document::Undo(int& layer)
{
	if (pending) return false;

	if (undoStack.empty()) return false;

	redoStack.push_back(std::move(map.layers));
	
	map.layers = std::move(undoStack.back());
	undoStack.pop_back();

	if (layer >= map.layers.size()) layer = -1;

	dirty = (undoStack.size() != savedDepth);

	CheckOverlaps();

	return true;
}

bool Document::Redo(int& layer)
{
	if (pending) return false;

	if (redoStack.empty()) return false;

	undoStack.push_back(std::move(map.layers));

	map.layers = std::move(redoStack.back());
	redoStack.pop_back();

	if (layer >= (int)map.layers.size()) layer = -1;

	dirty = (undoStack.size() != savedDepth);

	CheckOverlaps();

	return true;
}

bool Document::CanUndo() const
{
	return !undoStack.empty();
}

bool Document::CanRedo() const
{
	return !redoStack.empty();
}

void Document::CheckOverlaps()
{
	overlapWarnings.clear();
	

	for (auto kind : { LayerKind::Tile, LayerKind::Object }) {
		std::unordered_map<uint64_t, int> occupied;
		std::map<std::pair<int, int>, OverlapInfo> overlaps;
		std::unordered_set<std::string> ids;

		for (int i = 0; i < (int)map.layers.size(); ++i) {
			const Layer& l = map.layers[i];
			if (l.kind != kind) continue;

			// if same id duplicated in current kind, unity will share same tilemap or objects
			if (!ids.insert(l.id).second) {
				overlapWarnings.push_back({ l.id + ": duplicate layer id (data will be lost on import)", std::nullopt, i, i });
			}

			glm::ivec2 span = ResolveFootprint(l, catalog, map.grid);

			for (auto c : l.cells) {
				for (int y = 0; y < span.y; ++y) {
					for (int x = 0; x < span.x; ++x) {
						glm::ivec2 cell = c + glm::ivec2(x, y);

						auto [it, isNew] = occupied.try_emplace(CellPacking(cell), i);

						if (isNew) continue;

						int a = std::min(it->second, i);
						int b = std::max(it->second, i);

						OverlapInfo& info = overlaps[ {a, b} ];
						if (info.count == 0) info.firstCell = cell;
						info.count++;
					}
				}
			}
		}

		for (const auto& [pair, info] : overlaps) {
			const std::string& id_1 = map.layers[pair.first].id;
			const std::string& id_2 = map.layers[pair.second].id;

			std::string who = pair.first == pair.second ? id_1 + " (self)" : id_1 + " / " + id_2;

			std::string msg = who + ": overlap at (" + std::to_string(info.firstCell.x) + ", " + std::to_string(info.firstCell.y) + ")";

			if (info.count > 1) msg += " + " + std::to_string(info.count - 1) + " more cells";
			
			overlapWarnings.push_back( { msg, info.firstCell, pair.first, pair.second } );
		}
	}
}

void Document::LoadCatalog()
{
	for (int i = 0; i < map.layers.size(); ++i) {
		map.layers[i].color = DefaultLayerColor(i);
	}

	catalog = {};
	catalogLoaded = false;

	warnings.clear();

	if (auto cp = CatalogIO::FindCatalogPath(path)) {
		try {
			catalog.Load(CatalogIO::LoadCatalogData(*cp, warnings));
			catalog.dir = cp->parent_path();
			catalogLoaded = true;
		}
		catch (std::exception& e) {
			warnings.push_back(std::string("Catalog Load Failed: ") + e.what());
		}
	}
	else {
		warnings.push_back("catalog.json not found : footprints fall back to 1x1");
	}

	if (catalogLoaded) {
		for (const Layer& l : map.layers) {
			if (l.footprint.x == 0 && !catalog.Find(l.asset)) {
				warnings.push_back(l.id + ": asset not in catalog. shown as 1x1");
			}
		}
	}

	catalogVersion++;
}
