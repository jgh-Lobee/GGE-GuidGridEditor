#pragma once

// New Map Dialog. grid values for new map. same as MapSettingsDialog
// 새 맵 생성 창. 새 맵에 적용할 그리드 값을 설정. MapSettingsDialog 와 동일

#include "Map/GridMap.hpp"
#include "IO/GridParams.hpp"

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

	void Draw() {
		if (requestOpen) {
			ImGui::OpenPopup("New GridMap");
			requestOpen = false;
		}

		ImVec2 center = ImGui::GetMainViewport()->GetCenter();
		ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));

		isOpen = ImGui::BeginPopupModal("New GridMap", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		if (!isOpen) return;

		params.DrawFields();

		ImGui::Separator();

		ImGui::BeginDisabled(!params.IsValid());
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