#pragma once

#include "Map/GridMap.hpp"

#include <array>
#include <nlohmann/json.hpp>
#include <imgui.h>

struct GridParams {
	std::array<double, 3> cellSize = { 1, 1, 0 };
	std::array<double, 3> cellGap = { 0, 0, 0 };
	std::array<double, 2> pivot = { 0, 0  };

	static GridParams FromSource(const nlohmann::ordered_json& currentSource) {
		GridParams p;

		if (currentSource.contains("grid")) {
			const auto& g = currentSource["grid"];

			if (g.contains("cellSize")) {
				for (int i = 0; i < 3; ++i) {
					p.cellSize[i] = g["cellSize"][i].get<double>();
				}
			}

			if (g.contains("cellGap")) {
				for (int i = 0; i < 3; ++i) {
					p.cellGap[i] = g["cellGap"][i].get<double>();
				}
			}
		}

		if (currentSource.contains("pivot")) {
			for (int i = 0; i < 2; ++i) {
				p.pivot[i] = currentSource["pivot"][i].get<double>();
			}
		}

		return p;
	}

	void WriteTo(nlohmann::ordered_json& currentSource) const {
		currentSource["grid"]["cellSize"] = { cellSize[0], cellSize[1], cellSize[2] };
		currentSource["grid"]["cellGap"] = { cellGap[0], cellGap[1], cellGap[2] };
		currentSource["pivot"] = { pivot[0], pivot[1] };
	}

	GridSetting ToGrid() const {
		GridSetting g;
		g.cellSize = { (float)cellSize[0], (float)cellSize[1], (float)cellSize[2] };
		g.cellGap = { (float)cellGap[0], (float)cellGap[1], (float)cellGap[2] };
		return g;
	}

	bool IsValid() const {
		return cellSize[0] > 0 && cellSize[1] > 0 && cellGap[0] >= 0 && cellGap[1] >= 0;
	}

	void DrawFields() {
		ImGui::InputScalarN("Cell Size", ImGuiDataType_Double, cellSize.data(), 2, nullptr, nullptr, "%g");
		ImGui::InputScalarN("Cell Gap", ImGuiDataType_Double, cellGap.data(), 2, nullptr, nullptr, "%g");
		ImGui::InputScalarN("Pivot", ImGuiDataType_Double, pivot.data(), 2, nullptr, nullptr, "%g");

		if (!IsValid()) {
			ImGui::TextColored(ImVec4(1, 0.3f, 0.3f, 1), "Cellsize must be bigger than 0, Cellgap must be 0 or bigger");
		}
	}
};
