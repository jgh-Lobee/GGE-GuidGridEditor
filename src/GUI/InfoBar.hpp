#pragma once

// Summary info bar at the bottom. [mouse cell position | selection size and count / rectangle size only while dragging]
// 화면 맨 아래 요약 정보 바. [마우스 셀 위치 | 선택 크기와 개수 / 사각형 크기는 드래그 중일 때만]

#include "Camera/Camera.hpp"
#include "Input/input.hpp"
#include "Map/GridMap.hpp"

#include <imgui.h>
#include <imgui_internal.h>
#include <glm/glm.hpp>
#include <optional>

struct InfoBar {
	void Draw(int w, int h, const Camera& camera, const InputManager& inputmanager, bool uiWantsMouse, const GridSetting& grid, std::optional<CellRect> marquee, std::optional<int> selectCount, std::optional<glm::ivec2> rectSize) {
		if (!uiWantsMouse) {
			cell = grid.WorldToCell(camera.ScreenToWorld(inputmanager.GetMousePosition(), w, h));
		}

		ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(8, ImGui::GetStyle().FramePadding.y));

		ImGuiWindowFlags flags = ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings;
		bool visible = ImGui::BeginViewportSideBar("##InfoBar", nullptr, ImGuiDir_Down, ImGui::GetFrameHeight(), flags);

		ImGui::PopStyleVar();

		if (visible) {
			float cellWidth = ImGui::CalcTextSize("Cell (-0000000, -0000000)").x;

			ImGui::Text("Cell (%d, %d)", cell.x, cell.y);

			ImGui::SameLine(cellWidth + ImGui::GetStyle().WindowPadding.x * 2);
			ImGui::SeparatorEx(ImGuiSeparatorFlags_Vertical);
			ImGui::SameLine();

			if (marquee && selectCount) {
				glm::ivec2 size = marquee->GetRectSize();

				ImGui::Text("Selection (%d, %d) (%d cells)", size.x, size.y, *selectCount);
			}
			else if (rectSize) {
				ImGui::Text("Rectangle (%d, %d)", rectSize->x, rectSize->y);
			}
		}

		ImGui::End();
	}

private:
	glm::ivec2 cell{ 0 };
};
