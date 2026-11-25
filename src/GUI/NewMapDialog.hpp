#pragma once

#include "Map/GridMap.hpp"

#include <array>
#include <imgui.h>
#include <nlohmann/json.hpp>

struct NewMapDialog {
	std::array<double, 3> cellSize = { 1.f, 1.f, 0.f };
	std::array<double, 3> cellGap = { 0.f, 0.f, 0.f };
	std::array<double, 2> pivot = { 0.f, 0.f };

	void Open(const nlohmann::ordered_json& currentSource) {
		if (currentSource.contains("grid")) {
			const auto& g = currentSource["grid"];

			if (g.contains("cellSize")) {
				for (int i = 0; i < 3; ++i) {
					cellSize[i] = g["cellSize"][i].get<double>();
				}
			}

			if (g.contains("cellGap")) {
				for (int i = 0; i < 3; ++i) {
					cellGap[i] = g["cellGap"][i].get<double>();
				}
			}
		}

		if (currentSource.contains("pivot")) {
			for (int i = 0; i < 2; ++i){
				pivot[i] = currentSource["pivot"][i].get<double>();
			}
		}

		requestOpen = true;
	}

	bool IsOpen() const {
		return isOpen;
	}

	bool Create() {
		bool c = isCreated;

		isCreated = false;

		return c;
	}

	GridSetting Preview() const {
		GridSetting g;
		g.cellSize = { (float)cellSize[0], (float)cellSize[1], (float)cellSize[2] };
		g.cellGap = { (float)cellGap[0], (float)cellGap[1], (float)cellGap[2] };
		return g;
	}

	bool IsValid() const {
		return cellSize[0] > 0 && cellSize[1] > 0 && cellGap[0] >= 0 && cellGap[1] >= 0;
	}

	void Draw() {
		if (requestOpen) {
			ImGui::OpenPopup("New GridMap");
			requestOpen = false;
		}

		isOpen = ImGui::BeginPopupModal("New GridMap", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
		if (!isOpen) return;

		ImGui::InputScalarN("Cell Size", ImGuiDataType_Double, cellSize.data(), 2, nullptr, nullptr, "%g");
		ImGui::InputScalarN("Cell Gap", ImGuiDataType_Double, cellGap.data(), 2, nullptr, nullptr, "%g");
		ImGui::InputScalarN("Pivot", ImGuiDataType_Double, pivot.data(), 2, nullptr, nullptr, "%g");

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
		if (ImGui::Button("Cancle") || ImGui::IsKeyPressed(ImGuiKey_Escape)) {
			ImGui::CloseCurrentPopup();
		}

		ImGui::EndPopup();
	}

private:
	bool requestOpen = false;
	bool isOpen= false;
	bool isCreated = false;
};