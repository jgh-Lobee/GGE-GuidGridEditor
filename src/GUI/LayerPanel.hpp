#pragma once

// Layer Window.
// 레이어 창.

#include "Map/GridMap.hpp"
#include "Editor/EditorState.hpp"
#include <imgui.h>

struct LayerMove {
	int from = -1; 
	int to = -1;
};

struct LayerPanel {
	bool open = true;
	bool focused = false;
	bool deleteRequested = false;

	std::optional<LayerMove> Draw(GridMap& map, EditorState& editor, Catalog& catalog) {
		focused = false;
		deleteRequested = false;

		if (!open) return std::nullopt;

		LayerMove lm;

		float footer = editor.selectedLayer >= 0 ? ImGui::GetFrameHeightWithSpacing() * 5 : 0.f;

		if (ImGui::Begin("Layers", &open)) {
			focused = ImGui::IsWindowFocused(ImGuiFocusedFlags_ChildWindows);

			if (ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows | ImGuiHoveredFlags_NoPopupHierarchy) && ImGui::IsMouseClicked(ImGuiMouseButton_Left) && !ImGui::IsAnyItemHovered()) {
				editor.selectedLayer = -1;
			}

			if (ImGui::IsWindowFocused() && ImGui::IsKeyPressed(ImGuiKey_Escape)) {
				editor.selectedLayer = -1;
			}

			if (map.layers.empty()) {
				ImGui::TextDisabled("No Layers");
			}
			else if (ImGui::BeginTable("layers", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV | ImGuiTableFlags_SizingFixedFit | ImGuiTableFlags_ScrollY, ImVec2(0, -footer))) {
				ImGui::TableSetupScrollFreeze(0, 1);
				ImGui::TableSetupColumn("visible");
				ImGui::TableSetupColumn("id");
				ImGui::TableSetupColumn("kind");
				ImGui::TableSetupColumn("cells");
				ImGui::TableHeadersRow();

				for (int i = (int)map.layers.size() - 1; i >= 0; --i) {
					Layer& l = map.layers[i];

					ImGui::PushID(i);
					ImGui::TableNextRow();

					ImGui::TableSetColumnIndex(0);
					ImGui::Checkbox("##visible", &l.visible);
					ImGui::SameLine();
					ImGui::ColorEdit4("##color", &l.color.x, ImGuiColorEditFlags_NoInputs | ImGuiColorEditFlags_NoLabel);

					ImGui::TableSetColumnIndex(1);
					if (ImGui::Selectable(l.id.c_str(), editor.selectedLayer == i, ImGuiSelectableFlags_SpanAllColumns | ImGuiSelectableFlags_AllowOverlap)) {
						if (editor.selectedLayer == i) {
							editor.selectedLayer = -1;
							editor.selectedAsset = -1;
						}
						else {
							editor.selectedLayer = i;
							editor.selectedAsset = catalog.IndexOf(l.asset);
						}
					}

					if (ImGui::BeginPopupContextItem("layer_menu")) {
						editor.selectedLayer = i;
						editor.selectedAsset = catalog.IndexOf(l.asset);

						if (ImGui::IsKeyPressed(ImGuiKey_Escape)) {
							ImGui::CloseCurrentPopup();
						}

						if (ImGui::IsKeyPressed(ImGuiKey_Delete)) {
							deleteRequested = true;
							ImGui::CloseCurrentPopup();
						}

						if (ImGui::MenuItem("Delete", "Delete")) {
							deleteRequested = true;
						}

						ImGui::EndPopup();
					}
					
					if (ImGui::BeginDragDropSource()) {
						ImGui::SetDragDropPayload("GGE_Layer", &i, sizeof(int));
						ImGui::TextUnformatted(l.id.c_str());

						ImGui::EndDragDropSource();
					}
					if (ImGui::BeginDragDropTarget()) {
						if (const auto* p = ImGui::AcceptDragDropPayload("GGE_Layer")) {
							int from = *(const int*)p->Data;

							if (from != i) {
								lm = LayerMove{ from, i };
							}
						}

						ImGui::EndDragDropTarget();
					}

					ImGui::TableSetColumnIndex(2);
					ImGui::TextUnformatted(l.kind == LayerKind::Tile ? "tile" : "object");

					ImGui::TableSetColumnIndex(3);
					ImGui::Text("%d", (int)l.cells.size());

					ImGui::PopID();
				}

				ImGui::EndTable();
			}

			if (editor.selectedLayer >= 0 && editor.selectedLayer < (int)map.layers.size()) {
				const Layer& l = map.layers[editor.selectedLayer];

				ImGui::SeparatorText("Selected");
				ImGui::Text("id : %s", l.id.c_str());
				ImGui::Text("guid : %s", l.asset.guid.c_str());
				ImGui::SameLine();
				if (ImGui::SmallButton("Copy")) {
					ImGui::SetClipboardText(l.asset.guid.c_str());
				}
				ImGui::Text("localId: %lld", (long long)l.asset.localId);

				if (l.footprint.x == 0) {
					ImGui::Text("footprint auto");
				}
				else {
					ImGui::Text("footprint : %d x %d", l.footprint.x, l.footprint.y);
				}
			}
		}
		ImGui::End();

		if (lm.from == -1 || lm.to == -1) {
			return std::nullopt;
		}

		return lm;
	}
};