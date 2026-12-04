#pragma once

// Info Panel for debug. mouse in screen, world, cell coord. Whether it in a cell gap, window size, camera zoom, offset, FPS
// 디버깅 용 창. 마우스 화면, 월드, 셀 좌표. cell gap 에 있는지 여부, 창 크기, 카메라 줌, 오프셋, FPS

#include "Camera/Camera.hpp"
#include "Input/input.hpp"
#include "Map/GridMap.hpp"

#include <imgui.h>
#include <glm/glm.hpp>

struct InfoPanel {
	bool open = false;

	void Draw(int w, int h, const Camera& camera, const InputManager& inputmanager, const GridSetting& grid) {
		if (!open) return;

		glm::vec2 mouse = inputmanager.GetMousePosition();
		glm::vec2 world = camera.ScreenToWorld(mouse, w, h);
		glm::ivec2 cell = glm::ivec2(grid.WorldToCell(world));

		glm::vec2 local = world - glm::vec2(cell) * grid.Stride();

		bool isInGap = local.x > grid.cellSize.x || local.y > grid.cellSize.y;

		if (ImGui::Begin("Info", &open)) {
			ImGui::Text("Mouse : %.0f, %.0f", mouse.x, mouse.y);
			ImGui::Text("Window : %d, %d", w, h);

			ImGui::Separator();

			ImGui::Text("World : %.3f, %.3f", world.x, world.y);
			ImGui::Text("Cell : %d, %d", cell.x, cell.y);
			ImGui::Text("Is In Gap : %s", isInGap ? "yes" : "no");

			ImGui::Separator();

			ImGui::Text("Zoom : %.2f px/unit", camera.zoom);
			ImGui::Text("Offset : %.3f, %.3f", camera.offset.x, camera.offset.y);
			ImGui::Text("FPS : %.0f", ImGui::GetIO().Framerate);
		}

		ImGui::End();
	}
};