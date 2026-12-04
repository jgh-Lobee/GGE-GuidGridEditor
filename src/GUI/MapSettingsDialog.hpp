#pragma once

// Map Setting. previewing and setting cell size, cell gap, pivot and apply
// 맵 설정. cell size, cell gap, pivot을 확인, 설정하고 적용

#include "IO/GridParams.hpp"

#include <nlohmann/json.hpp>

struct MapSettingsDialog {
	void Open(const nlohmann::ordered_json& src) {
		params = GridParams::FromSource(src);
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
	bool requestOpen = false;
	bool isOpen = false;
	bool isModified = false;
};