#pragma once

// Palette Window. catalog assets with thumbnails and filter. A click selects the asset and ready to draw.
// 팔레트 창. 카탈로그 내용을 썸네일, 검색과 함께 띄움. 클릭 시 에셋을 선택하고 그리기 가능.

#include <imgui.h>
#include <vector>
#include <algorithm>

#include "Render/TextureCache.hpp"
#include "Map/GridMap.hpp"
#include "Map/Catalog.hpp"
#include "Editor/EditorState.hpp"


struct PalettePanel {
	ImGuiTextFilter filter;
	bool open = true;

	void Draw(const Catalog& catalog, const GridMap& map, EditorState& editor, TextureCache& texture) {
		if (!open) return;

		if (ImGui::Begin("Palette", &open)) {
			const auto& assets = catalog.data.assets;

			if (assets.empty()) {
				ImGui::TextDisabled("No Assets");
			}
			else {
				ImGui::SetNextItemWidth(-FLT_MIN);
				if (ImGui::InputTextWithHint("##search", "Search (a, b = or, -x = exclude)", filter.InputBuf, IM_ARRAYSIZE(filter.InputBuf))) {
					filter.Build();
				}

				if (ImGui::BeginChild("list", ImVec2(0, ImGui::GetFrameHeightWithSpacing() * -4))) {
					shown.clear();

					for (int i = 0; i < (int)assets.size(); ++i) {
						if (filter.PassFilter(assets[i].name.c_str())) {
							shown.push_back(i);
						}
					}

					const float icon = 32.f;

					ImGuiListClipper clipper;

					clipper.Begin((int)shown.size(), icon + ImGui::GetStyle().ItemSpacing.y);
					while (clipper.Step()) {
						for (int r = clipper.DisplayStart; r < clipper.DisplayEnd; ++r) {
							int i = shown[r];
							const CatalogEntry& ce = assets[i];
							int layer = FindLayer(map, AssetRef{ ce.guid, ce.localId });

							ImGui::PushID(i);
							ImVec2 start = ImGui::GetCursorPos();
							
							ImGui::BeginDisabled(!ce.Placeable());

							if (ImGui::Selectable("##row", editor.selectedAsset == i, ImGuiSelectableFlags_AllowOverlap, ImVec2(0, icon))) {
								editor.selectedAsset = i;
								editor.selectedLayer = layer;
							}

							ImGui::SetCursorPos(start);

							Texture t = ce.thumbnail.empty() ? Texture{} : texture.GetTexture(catalog.dir / ce.thumbnail);

							ImVec2 cursor = ImGui::GetCursorScreenPos();

							ImGui::Dummy(ImVec2(icon, icon));

							if (t.id) {
								float scale = icon / (float)std::max(t.height, t.width);
								ImVec2 size = { t.width * scale, t.height * scale };
								ImVec2 min(cursor.x + (icon - size.x) * 0.5f, cursor.y + (icon - size.y) * 0.5f);

								ImU32 tint = ImGui::GetColorU32(IM_COL32_WHITE);

								ImGui::GetWindowDrawList()->AddImage((ImTextureID)(intptr_t)t.id, min, ImVec2(min.x + size.x, min.y + size.y), ImVec2(0, 0), ImVec2(1, 1), tint);
							}

							ImGui::SameLine();
							ImGui::BeginGroup();
							ImGui::TextUnformatted(ce.name.c_str());
							ImGui::TextDisabled(layer >= 0 ? "%s (in map)" : "%s", ce.type.c_str());
							ImGui::EndGroup();
							
							ImGui::EndDisabled();

							if (!ce.Placeable() && ImGui::IsItemHovered(ImGuiHoveredFlags_AllowWhenDisabled)) {
								ImGui::SetTooltip("This is not a Sprite. Set Texture Type to Sprite in Unity");
							}

							ImGui::PopID();
						}
					}
				}
				ImGui::EndChild();

				if (editor.selectedAsset >= 0 && editor.selectedAsset < (int)assets.size()) {
					const CatalogEntry& ce = assets[editor.selectedAsset];
					ImGui::SeparatorText("Selected");
					ImGui::Text("%s, (%s, %s)", ce.name.c_str(), ce.type.c_str(), ce.placement.c_str());
					ImGui::Text("%.0f x %.0f px, PPU %.0f", ce.pixelSize.x, ce.pixelSize.y, ce.pixelsPerUnit);
				}
			}
		}
		ImGui::End();
	}

private:
	std::vector<int> shown;

};