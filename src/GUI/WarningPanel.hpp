#pragma once

// Warning Window. load warnings about map, overlaps and dulplicate layer ids. A click on an overlap moves the camera to there.
// 경고 창. 맵과 관련하여 겹침, 레이어 id 복제와 같은 내용을 띄움. 겹침 관련 내용 클릭 시 해당 위치로 이동

#include "Camera/Camera.hpp"
#include "Map/Document.hpp"
#include "Editor/EditorState.hpp"

#include <format>
#include <imgui.h>
#include <glm/glm.hpp>

struct WarningPanel {
	bool open = true;

	void Draw(const Document& doc, Camera& camera, EditorState& editor) {
		if (!open) return;

		glm::vec2 pv = doc.map.pivot;
		bool pivotWarning = doc.map.pivotMode == PivotMode::Bounds && !(pv.x >= 0 && pv.x <= 1 && pv.y >= 0 && pv.y <= 1);

		int total = (int)(doc.warnings.size() + doc.layerWarnings.size() + doc.overlapWarnings.size()) + (pivotWarning ? 1 : 0) + (doc.overlapCheckSkipped ? 1 : 0);

		std::string title = "Warnings (" + std::to_string(total) + ")###Warnings";
		if (ImGui::Begin(title.c_str(), &open)) {
			if (total == 0) {
				ImGui::TextDisabled("No Warnings");
			}
			else if (ImGui::BeginTable("Warnings", 2, ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerV)) {
				ImGui::TableSetupColumn("type", ImGuiTableColumnFlags_WidthFixed);
				ImGui::TableSetupColumn("message", ImGuiTableColumnFlags_WidthStretch);

				auto row = [](const char* type, std::string msg) {
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);
					ImGui::TextUnformatted(type);
					ImGui::TableSetColumnIndex(1);

					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 0.8f, 0.3f, 1.f));
					ImGui::TextWrapped("%s", msg.c_str());
					ImGui::PopStyleColor();
				};

				if (pivotWarning) {
					row("Map", std::format("Pivot ({}, {}) is out of range 0 ~ 1, Unity will clamp it. Fix it in Map Settings (Ctrl+Shift+M)", pv.x, pv.y));
				}

				if (doc.overlapCheckSkipped) {
					row("Map", "Overlap check skipped because map is too large.");
				}

				for (const std::string& s : doc.warnings) {
					row("Load", s);
				}

				for (const std::string& s : doc.layerWarnings) {
					row("Load", s);
				}


				for (int i = 0; i < (int)doc.overlapWarnings.size(); ++i) {
					const auto& w = doc.overlapWarnings[i];

					ImGui::PushID(i);
					ImGui::TableNextRow();
					ImGui::TableSetColumnIndex(0);

					bool clicked = ImGui::Selectable("Overlap", false, ImGuiSelectableFlags_SpanAllColumns);

					ImGui::TableSetColumnIndex(1);
					ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.f, 0.8f, 0.3f, 1.f));
					ImGui::TextWrapped("%s", w.text.c_str());
					ImGui::PopStyleColor();

					clicked |= ImGui::IsItemClicked();

					if (clicked) {
						if (w.cell) camera.CenterOn(doc.map.grid.CellCenter(*w.cell));
						editor.selectedLayer = w.layer_2;
						editor.selectedAsset = doc.catalog.IndexOf(doc.map.layers[w.layer_2].asset);
					}
					ImGui::PopID();
				}

				ImGui::EndTable();
			}
		}

		ImGui::End();
	}
};