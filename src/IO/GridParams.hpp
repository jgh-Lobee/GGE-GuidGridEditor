#pragma once

// Grid values edited in dialog. read from / write to map json.
// json 파일을 읽은 후 수정한 그리드 값을 작성.

#include "Map/GridMap.hpp"

#include <array>
#include <nlohmann/json.hpp>
#include <imgui.h>

struct GridParams {
	std::array<double, 3> cellSize = { 1, 1, 0 };
	std::array<double, 3> cellGap = { 0, 0, 0 };
	std::array<double, 2> pivot = { 0, 0  };

	bool originPivot = false;
	std::array<int, 2> originCell = { 0, 0 };

	// defending for reading from json. if it's not valid, for example, not a number, or not a arry, or not enough size, it will not be read and keep the default value
	template<size_t N>
	static void ReadArray(const nlohmann::ordered_json& src, const std::string& key, std::array<double, N>& out) {
		auto it = src.find(key);
		if (it == src.end() || !it->is_array() || it->size() < N) return;

		for (int i = 0; i < (int)N; ++i) {
			if (!(*it)[i].is_number()) return;
		}

		for (int i = 0; i < (int)N; ++i) {
			out[i] = it->operator[](i).get<double>();
		}
	}

	static GridParams FromSource(const nlohmann::ordered_json& currentSource) {
		GridParams p;

		auto g = currentSource.find("grid");
		if (g != currentSource.end() && g->is_object()) {
			ReadArray(*g, "cellSize", p.cellSize);
			ReadArray(*g, "cellGap", p.cellGap);
		}

		ReadArray(currentSource, "pivot", p.pivot);

		auto pm = currentSource.find("pivotMode");

		if (pm != currentSource.end() && pm->is_string() && *pm == "origin") {
			p.originPivot = true;
		}

		std::array<double, 2> oc = { 0, 0 };

		ReadArray(currentSource, "originCell", oc);
		p.originCell = { (int)oc[0], (int)oc[1] };

		return p;
	}

	void WriteTo(nlohmann::ordered_json& currentSource) const {
		currentSource["grid"]["cellSize"] = { cellSize[0], cellSize[1], cellSize[2] };
		currentSource["grid"]["cellGap"] = { cellGap[0], cellGap[1], cellGap[2] };
		currentSource["pivot"] = { pivot[0], pivot[1] };
		currentSource["pivotMode"] = originPivot ? "origin" : "bounds";
		currentSource["originCell"] = { originCell[0], originCell[1] };
	}

	GridSetting ToGrid() const {
		GridSetting g;
		g.cellSize = { (float)cellSize[0], (float)cellSize[1], (float)cellSize[2] };
		g.cellGap = { (float)cellGap[0], (float)cellGap[1], (float)cellGap[2] };
		return g;
	}

	bool IsValid() const {
		return IsCellSizeValid() && IsCellGapValid() && (originPivot || IsPivotValid());
	}

	bool IsCellSizeValid() const {
		return cellSize[0] > 0 && cellSize[1] > 0;
	}

	bool IsCellGapValid() const {
		return cellGap[0] >= 0 && cellGap[1] >= 0;
	}

	bool IsPivotValid() const {
		return pivot[0] >= 0 && pivot[0] <= 1 && pivot[1] >= 0 && pivot[1] <= 1;
	}

	void DrawFields() {
		ImGui::InputScalarN("Cell Size", ImGuiDataType_Double, cellSize.data(), 2, nullptr, nullptr, "%g");
		ImGui::InputScalarN("Cell Gap", ImGuiDataType_Double, cellGap.data(), 2, nullptr, nullptr, "%g");

		int pm = originPivot ? 1 : 0;

		const char* pms[] = { "Bounds", "Grid Origin" };

		if (ImGui::Combo("Pivot Mode", &pm, pms, 2)) {
			originPivot = pm == 1;
		}

		ImGui::BeginDisabled(originPivot);
		ImGui::InputScalarN("Pivot", ImGuiDataType_Double, pivot.data(), 2, nullptr, nullptr, "%g");
		ImGui::EndDisabled();

		ImGui::BeginDisabled(!originPivot);
		ImGui::InputInt2("Origin Cell", originCell.data());
		ImGui::EndDisabled();

		ImVec4 red(1, 0.3f, 0.3f, 1);

		if (!IsCellSizeValid()) {
			ImGui::TextColored(red, "Cell Size must be bigger than 0");
		}

		if (!IsCellGapValid()) {
			ImGui::TextColored(red, "Cell Gap must be 0 or bigger");
		}

		if (!originPivot && !IsPivotValid()) {
			ImGui::TextColored(red, "Pivot must be between 0 and 1");
		}
	}
};
