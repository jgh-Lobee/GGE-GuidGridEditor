#pragma once

// Draw Tool. Left drag places the selected asset, right drag erases.
// 그리기 도구. 좌클릭으로 배치하고 우클릭으로 삭제

#include "EditorState.hpp"
#include "Map/Document.hpp"
#include "Camera/Camera.hpp"
#include "Input/input.hpp"
#include "Bresenham.hpp"
#include "Map/LayerColor.hpp"
#include "PlacePreview.hpp"
#include "GUI/PalettePanel.hpp"

#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <climits>
#include <optional>

struct PlaceTool {
	static constexpr glm::ivec2 INITIAL_CELL_POS = { INT_MIN, INT_MIN };

	void Update(const InputManager& input, const Camera& camera, int w, int h, bool uiWantsMouse, Document& doc, EditorState& editor) {
		if (editor.tool != Tool::Draw) return;

		bool place = input.IsMousePressed(SDL_BUTTON_LEFT);
		bool erase = input.IsMousePressed(SDL_BUTTON_RIGHT);

		if (!place && !erase) {
			if (stroking) doc.EndEdit();

			stroking = false;
			lastCell = INITIAL_CELL_POS;
			return;
		}

		if (!stroking) {
			if (uiWantsMouse) return; // preventing from stroking on panel

			stroking = true;
			doc.BeginEdit();
		}

		glm::ivec2 cell = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));
		if (cell == lastCell) return; // don't update on the same cell

		int layer = place ? PlaceTarget(doc, editor) : editor.selectedLayer;
		
		glm::ivec2 from = lastCell == INITIAL_CELL_POS ? cell : lastCell;

		Bresenham::ForEachCellOnLine(from, cell, [&](glm::ivec2 c) {
			if (place) doc.Place(layer, c);
			else if (erase) doc.Erase(layer, c);	
		});
		
		lastCell = cell;
	}

	std::optional<PlacePreview> Preview(const InputManager& input, const Camera& camera, int w, int h, bool uiWantsMouse, const Document& doc, const EditorState& editor) {
		if (editor.tool != Tool::Draw) return std::nullopt;
		if (uiWantsMouse) return std::nullopt;
		if (input.IsMousePressed(SDL_BUTTON_RIGHT)) return std::nullopt;

		const auto& layers = doc.map.layers;
		const auto& assets = doc.catalog.data.assets;

		Layer tmp;
		const Layer* l = nullptr;

		if (editor.selectedLayer >= 0 && editor.selectedLayer < (int)layers.size()) {
			l = &layers[editor.selectedLayer];
		}
		else if (editor.selectedAsset >= 0 && editor.selectedAsset < (int)assets.size()) {
			const CatalogEntry& ce = assets[editor.selectedAsset];

			if (!ce.Placeable()) return std::nullopt;

			AssetRef ref = { ce.guid, ce.localId };

			if (int exist = FindLayer(doc.map, ref); exist >= 0) {
				l = &layers[exist];
			}
			else {
				tmp.asset = ref;
				tmp.color = DefaultLayerColor((int)layers.size());
				l = &tmp;
			}
		}
		else return std::nullopt;

		PlacePreview p;
		p.cell = doc.map.grid.WorldToCell(camera.ScreenToWorld(input.GetMousePosition(), w, h));
		p.span = ResolveFootprint(*l, doc.catalog, doc.map.grid);
		p.asset = l->asset;
		p.blocked = !doc.CanPlace(*l, p.cell);
		p.color = p.blocked ? glm::vec4(1.f, 0.2f, 0.2f, 0.6f) : l->color;
		p.color.a = 0.5f;
		
		return p;
	}

private:
	bool stroking = false;
	glm::ivec2 lastCell = INITIAL_CELL_POS;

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