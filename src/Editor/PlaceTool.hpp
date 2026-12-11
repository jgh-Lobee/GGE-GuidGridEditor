#pragma once

// Draw Tool. Left drag places the selected asset, right drag erases. Erase tool erases with left drag
// Rectangle Tool. Dragging in Rect / RectFill mode, or Shift / Ctrl+Shift + drag in Draw mode.
// 그리기 도구. 좌클릭으로 배치하고 우클릭으로 삭제. 지우기 도구는 좌클릭으로 삭제
// 사각형 도구. 사각형 도구에서 드래그 또는 그리기 모드에서 Shift / Ctrl+Shift + 드래그

#include "EditorState.hpp"
#include "Map/Document.hpp"
#include "Camera/Camera.hpp"
#include "Input/input.hpp"
#include "Bresenham.hpp"
#include "Map/LayerColor.hpp"
#include "PlacePreview.hpp"
#include "GUI/PalettePanel.hpp"
#include "Render/CellStyle.hpp"

#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <algorithm>
#include <climits>
#include <cstdint>
#include <optional>
#include <vector>

enum class Shape {
	Free,
	Rect,
	RectFill
};

struct PlaceTool {
	static constexpr glm::ivec2 INITIAL_CELL_POS = { INT_MIN, INT_MIN };
	static constexpr int64_t MAX_RECT_COUNT = 10000;

	void Update(const InputManager& input, const Camera& camera, int w, int h, bool uiWantsMouse, Document& doc, EditorState& editor) {
		if (!IsPaintTool(editor.tool)) return;

		bool left = input.IsMousePressed(SDL_BUTTON_LEFT);
		bool right = input.IsMousePressed(SDL_BUTTON_RIGHT);

		if (!left && !right) {
			if (stroking) EndStroke(doc, editor);

			stroking = false;
			canceled = false;
			lastCell = INITIAL_CELL_POS;
			return;
		}

		if (canceled) return;

		glm::ivec2 cell = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));

		if (!stroking) {
			if (uiWantsMouse) return;

			stroking = true;
			erase = right || editor.tool == Tool::Erase;
			shape = StrokeShape(editor.tool);
			start = cell;

			if (shape == Shape::Free) doc.BeginEdit();
		}

		if (shape != Shape::Free && input.IsKeyPressed(SDLK_ESCAPE)) {
			stroking = false;
			canceled = true;
			rectPreview.reset();
			return;
		}

		if (cell == lastCell) return;

		if (shape == Shape::Free) {
			int layer = erase ? editor.selectedLayer : PlaceTarget(doc, editor);

			glm::ivec2 from = lastCell == INITIAL_CELL_POS ? cell : lastCell;

			Bresenham::ForEachCellOnLine(from, cell, [&](glm::ivec2 c) {
				if (erase) doc.Erase(layer, c);
				else doc.Place(layer, c);
			});
		}
		else {
			current = cell;
			UpdateRect(doc, editor);
		}

		lastCell = cell;
	}

	std::optional<PlacePreview> Preview(const InputManager& input, const Camera& camera, int w, int h, bool uiWantsMouse, const Document& doc, const EditorState& editor) {
		if (!IsPaintTool(editor.tool)) return std::nullopt;

		if (stroking && shape != Shape::Free) return rectPreview;

		if (uiWantsMouse) return std::nullopt;
		if (editor.tool == Tool::Erase || input.IsMousePressed(SDL_BUTTON_RIGHT)) return std::nullopt;

		Layer tmp;
		const Layer* l = TargetLayer(doc, editor, tmp);

		if (!l) return std::nullopt;

		glm::ivec2 cell = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));

		PlacePreview p;
		p.cells = { cell };
		p.blocked = { !doc.CanPlace(*l, cell) };
		p.span = ResolveFootprint(*l, doc.catalog, doc.map.grid);
		p.asset = l->asset;
		p.color = l->color;
		p.color.a = CellStyle::PREVIEW_ALPHA;

		return p;
	}

	std::optional<std::pair<int, int>> EraseHover(const InputManager& input, const Camera& camera, int w, int h, bool uiWantsMouse, const Document& doc, const EditorState& editor) const {
		if (editor.tool != Tool::Erase || stroking || uiWantsMouse) return std::nullopt;

		glm::ivec2 cell = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));
		int i = doc.FindInstance(editor.selectedLayer, cell);

		if (i < 0) return std::nullopt;

		return std::make_pair(editor.selectedLayer, i);
	}

	std::optional<CellRect> Area() const {
		if (!stroking || shape == Shape::Free) return std::nullopt;
		if (!erase && !tooMany) return std::nullopt;

		return CellRect::GetCellRect(start, current);
	}

	std::optional<glm::ivec2> RectSize() const {
		if (!stroking || shape == Shape::Free) return std::nullopt;

		return rectSize;
	}

private:
	bool stroking = false;
	bool canceled = false;
	bool erase = false;
	bool tooMany = false;

	Shape shape = Shape::Free;

	glm::ivec2 lastCell = INITIAL_CELL_POS;
	glm::ivec2 start{ 0 };
	glm::ivec2 current{ 0 };
	glm::ivec2 rectSize{ 1 };

	std::optional<PlacePreview> rectPreview;
	std::vector<int> eraseTargets;

	static Shape StrokeShape(Tool tool) {
		SDL_Keymod mod = SDL_GetModState();

		if (mod & SDL_KMOD_SHIFT) return (mod & SDL_KMOD_CTRL) ? Shape::RectFill : Shape::Rect;

		if (tool == Tool::Rect) return Shape::Rect;
		if (tool == Tool::RectFill) return Shape::RectFill;

		return Shape::Free;
	}

	static int FloorDiv(int a, int b) {
		int q = a / b;

		if ((a % b != 0) && ((a < 0) != (b < 0))) q--;

		return q;
	}

	static bool RectPositions(glm::ivec2 start, glm::ivec2 current, glm::ivec2 footprint, bool empty, std::vector<glm::ivec2>& out) {
		int dist_x = FloorDiv(current.x - start.x, footprint.x);
		int dist_y = FloorDiv(current.y - start.y, footprint.y);

		int x0 = std::min(0, dist_x);
		int x1 = std::max(0, dist_x);
		int y0 = std::min(0, dist_y);
		int y1 = std::max(0, dist_y);

		int64_t nx = (int64_t)x1 - x0 + 1;
		int64_t ny = (int64_t)y1 - y0 + 1;
		int64_t count = nx * ny;

		if (empty) {
			count -= std::max<int64_t>(0, nx - 2) * std::max<int64_t>(0, ny - 2);
		}

		if (count > MAX_RECT_COUNT) return false;

		auto pos = [&](int x, int y) {
			return start + glm::ivec2(x * footprint.x, y * footprint.y);
		};

		for (int y = y0; y <= y1; ++y) {
			bool edge = (y == y0 || y == y1);

			if (empty && !edge) {
				out.push_back(pos(x0, y));
				if (x1 != x0) out.push_back(pos(x1, y));

				continue;
			}

			for (int x = x0; x <= x1; ++x) {
				out.push_back(pos(x, y));
			}
		}

		return true;
	}

	std::vector<int> EraseTargets(const Document& doc, int layer) const {
		CellRect r = CellRect::GetCellRect(start, current);
		std::vector<int> hits = doc.FindInstanceInRange(layer, r);

		glm::ivec2 size = r.GetRectSize();

		if (shape == Shape::RectFill || size.x < 3 || size.y < 3) return hits;

		const Layer& l = doc.map.layers[layer];
		glm::ivec2 span = ResolveFootprint(l, doc.catalog, doc.map.grid);
		CellRect inner = { r.min + 1, r.max - 1 };

		std::erase_if(hits, [&](int i) {
			glm::ivec2 c = l.cells[i];

			return c.x >= inner.min.x && c.x + span.x - 1 <= inner.max.x 
				&& c.y >= inner.min.y && c.y + span.y - 1 <= inner.max.y;
		});

		return hits;
	}

	void UpdateRect(const Document& doc, const EditorState& editor) {
		rectPreview.reset();
		eraseTargets.clear();

		tooMany = false;
		rectSize = CellRect::GetCellRect(start, current).GetRectSize();

		if (erase) {
			int layer = editor.selectedLayer;

			if (layer < 0 || layer >= (int)doc.map.layers.size()) return;

			const Layer& l = doc.map.layers[layer];

			eraseTargets = EraseTargets(doc, layer);

			PlacePreview p;
			p.span = ResolveFootprint(l, doc.catalog, doc.map.grid);
			p.color = CellStyle::BLOCKED_COLOR;

			for (int i : eraseTargets) {
				p.cells.push_back(l.cells[i]);
				p.blocked.push_back(false);
			}

			rectPreview = std::move(p);
			return;
		}

		Layer tmp;
		const Layer* l = TargetLayer(doc, editor, tmp);

		if (!l) return;

		glm::ivec2 footprint = ResolveFootprint(*l, doc.catalog, doc.map.grid);

		PlacePreview p;
		p.span = footprint;

		if (!RectPositions(start, current, footprint, shape == Shape::Rect, p.cells)) {
			tooMany = true;
			return;
		}

		glm::ivec2 min = p.cells.front();
		glm::ivec2 max = p.cells.front();

		for (auto c : p.cells) {
			min = glm::min(min, c);
			max = glm::max(max, c);
		}

		rectSize = max + footprint - min;

		std::vector<bool> can = doc.CanPlaceMany(*l, p.cells);

		for (bool b : can) {
			p.blocked.push_back(!b);
		}

		p.asset = l->asset;
		p.color = l->color;
		p.color.a = CellStyle::PREVIEW_ALPHA;

		rectPreview = std::move(p);
	}

	void EndStroke(Document& doc, EditorState& editor) {
		if (shape == Shape::Free) {
			doc.EndEdit();
			return;
		}

		if (!rectPreview) return;

		doc.BeginEdit();

		if (erase) {
			doc.EraseMany(editor.selectedLayer, eraseTargets);
		}
		else {
			int layer = PlaceTarget(doc, editor);
			doc.PlaceMany(layer, rectPreview->cells);
		}

		doc.EndEdit();

		rectPreview.reset();
		eraseTargets.clear();
	}

	static const Layer* TargetLayer(const Document& doc, const EditorState& editor, Layer& tmp) {
		const auto& layers = doc.map.layers;
		const auto& assets = doc.catalog.data.assets;

		if (editor.selectedLayer >= 0 && editor.selectedLayer < (int)layers.size()) {
			return &layers[editor.selectedLayer];
		}

		if (editor.selectedAsset < 0 || editor.selectedAsset >= (int)assets.size()) return nullptr;

		const CatalogEntry& ce = assets[editor.selectedAsset];

		if (!ce.Placeable()) return nullptr;

		AssetRef ref = { ce.guid, ce.localId };

		int exist = FindLayer(doc.map, ref);
		if (exist >= 0) return &layers[exist];

		tmp.asset = ref;
		tmp.color = DefaultLayerColor((int)layers.size());

		return &tmp;
	}

	static int PlaceTarget(Document& doc, EditorState& editor) {
		if (editor.selectedLayer >= 0) return editor.selectedLayer;

		const auto& asset = doc.catalog.data.assets;

		if (editor.selectedAsset < 0 || editor.selectedAsset >= (int)asset.size()) return -1;

		const CatalogEntry& ce = asset[editor.selectedAsset];

		if (!ce.Placeable()) return -1;

		int existing = FindLayer(doc.map, AssetRef{ ce.guid, ce.localId });

		if (existing >= 0) return editor.selectedLayer = existing;

		return editor.selectedLayer = doc.AddLayer(ce);
	}
};
