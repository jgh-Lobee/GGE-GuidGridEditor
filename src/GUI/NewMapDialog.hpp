#pragma once

#include "Map/GridMap.hpp"

#include <array>
#include <imgui.h>
#include <nlohmann/json.hpp>

struct NewMapDialog {
	void Open(const nlohmann::ordered_json& currentSource) {
		params = GridParams::FromSource(currentSource);

		requestOpen = true;
	}

	bool IsOpen() const {
		return isOpen;
	}

	std::optional<GridParams> Created() {
		if (!isCreated) return std::nullopt;
		isCreated = false;

		return params;
	}

	GridSetting Preview() const {
		return params.ToGrid();
	}

	bool IsValid() const {
		return params.cellSize[0] > 0 && params.cellSize[1] > 0 && params.cellGap[0] >= 0 && params.cellGap[1] >= 0;
	}

	void Draw() {
		if (requestOpen) {
			ImGui::OpenPopup("New GridMap");
			requestOpen = false;
		}

		ImVec2 center = ImGui::GetMainViewport()->GetCenter();
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

		isOpen = ImGui::BeginPopupModal("New GridMap", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		if (!isOpen) return;

		ImGui::InputScalarN("Cell Size", ImGuiDataType_Double, params.cellSize.data(), 2, nullptr, nullptr, "%g");
		ImGui::InputScalarN("Cell Gap", ImGuiDataType_Double, params.cellGap.data(), 2, nullptr, nullptr, "%g");
		ImGui::InputScalarN("Pivot", ImGuiDataType_Double, params.pivot.data(), 2, nullptr, nullptr, "%g");

		if (!IsValid()) {
			ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "Cellsize must be bigger than 0, Cellgap must be 0 or bigger");
		}

		ImGui::Separator();

		ImGui::BeginDisabled(!IsValid());

		if (ImGui::Button("Create...")) {
			isCreated = true;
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
	bool requestOpen = false;
	bool isOpen= false;
	bool isCreated = false;
};