#include "Document.hpp"

#include "IO/GridMapIO.hpp"
#include "IO/CatalogIO.hpp"
#include "IO/Utf8.hpp"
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

std::optional<std::string> Document::ReloadCatalog()
{
	auto cp = CatalogIO::FindCatalogPath(path);
	if (!cp) {
		return "Catalog load failed: " + CatalogIO::MissingReason(path);
	}

	std::vector<std::string> w;
	Catalog next;

	try {
		next.Load(CatalogIO::LoadCatalogData(*cp, w));
		next.dir = cp->parent_path();
	}
	catch (std::exception& e) {
		return std::string("Catalog load failed: ") + Utf8::FromPath(*cp) + ": " + e.what();
	}

	catalog = std::move(next);
	catalogLoaded = true;
	warnings = std::move(w);

	catalogVersion++;

	CheckOverlaps();
	CheckLayerAssets();

	return std::nullopt;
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

void Document::MoveLayer(int from, int to)
{
	int n = (int)map.layers.size();

	if (from < 0 || from >= n || to < 0 || to >= n || from == to) return;

	auto b = map.layers.begin();

	if (from < to) {
		std::rotate(b + from, b + from + 1, b + to + 1);
	}
	else {
		std::rotate(b + to, b + from, b + from+ 1);
	}

	dirty = true;
	editChanged = true;
}

void Document::RemoveLayer(int layer)
{
	if (layer < 0 || layer >= (int)map.layers.size()) return;

	map.layers.erase(map.layers.begin() + layer);

	dirty = true;
	editChanged = true;
}

void Document::CheckLayerAssets()
{
	layerWarnings.clear();

	if (!catalogLoaded) return;

	for (const Layer& l : map.layers) {
		const CatalogEntry* ce = catalog.Find(l.asset);

		if (!ce) {
			if (l.footprint.x == 0) {
				layerWarnings.push_back("Layer \"" + l.id + "\": Asset not in catalog (guid " + l.asset.guid + "), shown as 1x1");
			}
		}
		else if (!ce->Placeable()) {
			layerWarnings.push_back("Layer \"" + l.id + "\": Asset is not a Sprite (" + ce->name + "), Unity cannot generate it");
		}
	}
}

void Document::ApplyGridParam(const GridParams& params)
{
	params.WriteTo(source);
	map.grid = params.ToGrid();
	map.pivot = { (float)params.pivot[0], (float)params.pivot[1] };
	map.pivotMode = params.originPivot ? PivotMode::Origin : PivotMode::Bounds;
	map.originCell = { params.originCell[0], params.originCell[1] };

	dirty = true;
	savedDepth = -1;
	CheckOverlaps();
}

std::optional<glm::vec2> Document::BoundsPivotCell() const
{
	auto bounds = GetCellBounds();
	if (!bounds) return std::nullopt;

	glm::vec2 t = glm::clamp(map.pivot, glm::vec2(0.f), glm::vec2(1.f));

	return glm::mix(bounds->min, bounds->max, t) / map.grid.Stride();
}

std::optional<CellBounds> Document::GetCellBounds() const
{
	bool hasCell = false;
	glm::ivec2 min{ 0 };
	glm::ivec2 max{ 0 };

	for (const Layer& l : map.layers) {
		glm::ivec2 span = ResolveFootprint(l, catalog, map.grid);

		for (glm::ivec2 c : l.cells) {
			glm::ivec2 far = c + span - 1;

			if (!hasCell) {
				min = c;
				max = far;
				hasCell = true;

				continue;
			}

			min = glm::min(min, c);
			max = glm::max(max, far);
		}
	}

	if (!hasCell) return std::nullopt;

	glm::vec2 stride = map.grid.Stride();

	CellBounds bounds;
	bounds.min = glm::vec2(min) * stride;
	bounds.max = glm::vec2(max) * stride + glm::vec2(map.grid.cellSize);

	return bounds;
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

	int e = FindInstance(layer, pos);

	Layer& l = map.layers[layer];

	if (e < 0) return false;

	l.cells.erase(l.cells.begin() + e);

	dirty = true;
	editChanged = true;
	return true;
}

void Document::EraseMany(int layer, std::vector<int> indices) {
	std::sort(indices.begin(), indices.end(), std::greater<int>());

	indices.erase(std::unique(indices.begin(), indices.end()), indices.end());
	
	Layer& l = map.layers[layer];
	
	for (int n : indices) {
		if (n >= 0 && n < (int)l.cells.size()) {
			l.cells.erase(l.cells.begin() + n);
			
			dirty = true;
			editChanged = true;
		}
	}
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

std::vector<bool> Document::CanPlaceMany(const Layer& l, const std::vector<glm::ivec2>& positions) const
{
	glm::ivec2 span = ResolveFootprint(l, catalog, map.grid);

	std::unordered_set<uint64_t> occupied;

	for (auto c : l.cells) {
		for (int y = 0; y < span.y; ++y) {
			for (int x = 0; x < span.x; ++x) {
				occupied.insert(CellPacking(c + glm::ivec2(x, y)));
			}
		}
	}

	std::vector<bool> result(positions.size(), true);

	for (int i = 0; i < (int)positions.size(); ++i) {
		for (int y = 0; y < span.y && result[i]; ++y) {
			for (int x = 0; x < span.x; ++x) {
				if (occupied.contains(CellPacking(positions[i] + glm::ivec2(x, y)))) {
					result[i] = false;
					break;
				}
			}
		}
	}

	return result;
}

void Document::PlaceMany(int layer, const std::vector<glm::ivec2>& positions)
{
	if (layer < 0 || layer >= (int)map.layers.size()) return;

	Layer& l = map.layers[layer];

	std::vector<bool> can = CanPlaceMany(l, positions);

	for (int i = 0; i < (int)positions.size(); ++i) {
		if (!can[i]) continue;

		l.cells.push_back(positions[i]);

		dirty = true;
		editChanged = true;
	}
}

void Document::Move(int layer, const std::vector<int>& indices, glm::ivec2 offset)
{
	if (layer < 0 || layer >= map.layers.size()) return;

	bool moved = false;

	Layer& l = map.layers[layer];

	for (int n : indices) {
		if (n >= 0 && n < l.cells.size()) {
			l.cells[n] += offset;
			moved = true;
		}
	}

	if (moved) {
		dirty = true;
		editChanged = true;
	}
}

std::vector<bool> Document::OverlapOthersMany(int layer, const std::vector<glm::ivec2>& positions, const std::vector<int>& ignore) const
{
	std::vector<bool> res(positions.size(), false);

	if (layer < 0 || layer >= map.layers.size()) return res;

	const Layer& l = map.layers[layer];
	glm::ivec2 span = ResolveFootprint(l, catalog, map.grid);

	std::vector<bool> ignores(l.cells.size(), false);

	for (int n : ignore) {
		if (n >= 0 && n < (int)ignores.size()) ignores[n] = true;
	}

	std::unordered_set<uint64_t> occupied;


	for (int i = 0; i < (int)l.cells.size(); ++i) {
		if (ignores[i]) continue;

		for (int y = 0; y < span.y; ++y) {
			for (int x = 0; x < span.x; ++x) {
				occupied.insert(CellPacking(l.cells[i] + glm::ivec2(x, y)));
			}
		}
	}

	for (int i = 0; i < (int)positions.size(); ++i) {
		for (int y = 0; y < span.y && !res[i]; ++y) {
			for (int x = 0; x < span.x; ++x) {
				if (occupied.contains(CellPacking(positions[i] + glm::ivec2(x, y)))) {
					res[i] = true;
					break;
				}
			}
		}
	}

	return res;
}

void Document::Save()
{
	GridMapIO::SaveGridMap(path, map, source);
	
	savedDepth = (int)undoStack.size();

	dirty = false;
}

void Document::SaveAs(const std::filesystem::path& newPath)
{
	GridMapIO::SaveGridMap(newPath, map, source);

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
		CheckLayerAssets();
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
	CheckLayerAssets();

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
	CheckLayerAssets();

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
	overlapCheckSkipped = false;	


	for (auto kind : { LayerKind::Tile, LayerKind::Object }) {
		std::unordered_set<std::string> ids;

		for (int i = 0; i < (int)map.layers.size(); ++i) {
			const Layer& l = map.layers[i];
			if (l.kind != kind) continue;

			// if same id duplicated in current kind, unity will share same tilemap or objects
			if (!ids.insert(l.id).second) {
				overlapWarnings.push_back({ l.id + ": duplicate layer id (data will be lost on import)", std::nullopt, i, i });
			}
		}
	}

	uint64_t overlapCount = 0;
	for (const auto& l : map.layers) {
		glm::ivec2 span = ResolveFootprint(l, catalog, map.grid);	
		overlapCount += (uint64_t)l.cells.size() * (uint64_t)span.x * (uint64_t)span.y;
	}

	if (overlapCount > MAX_OVERLAP_COUNT) {
		overlapCheckSkipped = true;

		return;
	}

	for (auto kind : { LayerKind::Tile, LayerKind::Object }) {
		std::unordered_map<uint64_t, int> occupied;
		std::map<std::pair<int, int>, OverlapInfo> overlaps;

		for (int i = 0; i < (int)map.layers.size(); ++i) {
			const Layer& l = map.layers[i];
			if (l.kind != kind) continue;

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

int Document::FindInstance(int layer, glm::ivec2 cell) const
{
	if (layer < 0 || layer >= (int)map.layers.size() || !map.layers[layer].visible) return -1;

	const Layer& l = map.layers[layer];

	glm::ivec2 span = ResolveFootprint(l, catalog, map.grid);

	for (int i = (int)l.cells.size() - 1; i >= 0; --i) {
		if (IsInSpanArea(l.cells[i], span, cell)) {
			return i;
		}
	}

	return -1;
}

std::vector<int> Document::FindInstanceInRange(int layer, const CellRect& rect) const
{
	std::vector<int> instances;

	if (layer < 0 || layer >= (int)map.layers.size() || !map.layers[layer].visible) return instances;

	const Layer& l = map.layers[layer];

	glm::ivec2 span = ResolveFootprint(l, catalog, map.grid);


	for (int i = (int)l.cells.size() - 1; i >= 0; --i) {
		auto cell = l.cells[i];

		bool hit = cell.x <= rect.max.x && rect.min.x < cell.x + span.x
				&& cell.y <= rect.max.y && rect.min.y < cell.y + span.y;

		if (hit) instances.push_back(i);
	}

	return instances;
}

void Document::LoadCatalog()
{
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
			warnings.push_back(std::string("Catalog load failed: ") + Utf8::FromPath(*cp) + ": " + e.what());
		}
	}
	else {
		warnings.push_back(CatalogIO::MissingReason(path) + ", footprints fall back to 1x1");
	}

	CheckLayerAssets();

	catalogVersion++;
}
