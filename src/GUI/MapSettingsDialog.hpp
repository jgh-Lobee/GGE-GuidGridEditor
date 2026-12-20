#pragma once

// Map Setting. previewing and setting cell size, cell gap, pivot and apply
// 맵 설정. cell size, cell gap, pivot을 확인, 설정하고 적용

#include "IO/GridParams.hpp"

#include <nlohmann/json.hpp>
#include <glm/glm.hpp>
#include <optional>
#include <array>

struct MapSettingsDialog {
	void Open(const nlohmann::ordered_json& src, std::optional<glm::vec2> boundsPivotCell) {
		params = GridParams::FromSource(src);
		boundsPivot = boundsPivotCell;
		keptCell.reset();
		requestOpen = true;
	}

	bool IsOpen() const {
		return isOpen;
	}

	GridSetting Preview() const {
		return params.ToGrid();
	}

	std::optional<GridParams> Applied() {
		if (!isModified) return std::nullopt;

		isModified = false;
		return params;
	}

	void Draw() {
		if (requestOpen) {
			ImGui::OpenPopup("Map Settings");
			requestOpen = false;
		}
		
		ImVec2 center = ImGui::GetMainViewport()->GetCenter();
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

		isOpen = ImGui::BeginPopupModal("Map Settings", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		if (!isOpen) return;

		params.DrawFields();

		if (params.originPivot && boundsPivot) {
			if (ImGui::Button("Keep Position")) {
				glm::vec2 cell = glm::round(*boundsPivot);

				params.originCell = { (int)cell.x, (int)cell.y };
				keptCell = params.originCell;
			}

			ImGui::SetItemTooltip("Set Origin Cell so the map does not move in Unity");

			if (keptCell && *keptCell == params.originCell) {
				glm::vec2 offset = (glm::vec2((float)params.originCell[0], (float)params.originCell[1]) - *boundsPivot) * params.ToGrid().Stride();

				if (glm::length(offset) > 0.0001f) {
					ImGui::TextColored(ImVec4(1.f, 0.8f, 0.3f, 1.f), "Move the placed prefab by (%.3f, %.3f) in Unity", offset.x, offset.y);
				}
				else {
					ImGui::TextDisabled("The map stays in place in Unity");
				}
			}
		}

		ImGui::Separator();

		ImGui::BeginDisabled(!params.IsValid());

		if (ImGui::Button("Apply")) {
			isModified = true;
			ImGui::CloseCurrentPopup();
		}
		ImGui::EndDisabled();

		ImGui::SameLine();
		if (ImGui::Button("Cancel") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}



private:
	GridParams params;
	std::optional<glm::vec2> boundsPivot;
	std::optional<std::array<int, 2>> keptCell;
	bool requestOpen = false;
	bool isOpen = false;
	bool isModified = false;
};