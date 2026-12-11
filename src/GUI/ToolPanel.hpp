#pragma once

// Tool bar on the left.
// 왼쪽 도구 바.

#include "Editor/EditorState.hpp"

#include <imgui.h>
#include <imgui_internal.h>

struct ToolPanel {
	void Draw(const KeyMap& keymap, EditorState& editor, Commands& out) {
		float width = 32 + ImGui::GetStyle().WindowPadding.x * 2;
		if (ImGui::BeginViewportSideBar("##Tool", nullptr, ImGuiDir_Left, width, ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoSavedSettings)) {
			ImGui::PushStyleVar(ImGuiStyleVar_SelectableTextAlign, ImVec2(0.5f, 0.5f));

			if (ImGui::Selectable("M", editor.tool == Tool::Move, 0, ImVec2(32, 32))) out.set((size_t)Command::ToolMove);
			ImGui::SetItemTooltip("Move (%s)", keymap.Label(Command::ToolMove));

			if (ImGui::Selectable("B", editor.tool == Tool::Draw, 0, ImVec2(32, 32))) out.set((size_t)Command::ToolDraw);
			ImGui::SetItemTooltip("Draw (%s)", keymap.Label(Command::ToolDraw));

			if (ImGui::Selectable("E", editor.tool == Tool::Erase, 0, ImVec2(32, 32))) out.set((size_t)Command::ToolErase);
			ImGui::SetItemTooltip("Erase (%s)", keymap.Label(Command::ToolErase));

			if (ImGui::Selectable("##Rect", editor.tool == Tool::Rect, 0, ImVec2(32, 32))) out.set((size_t)Command::ToolRect);
			ImGui::SetItemTooltip("Rectangle (%s)\nShift+Drag while drawing", keymap.Label(Command::ToolRect));
			DrawRectIcon(false);

			if (ImGui::Selectable("##RectFill", editor.tool == Tool::RectFill, 0, ImVec2(32, 32))) out.set((size_t)Command::ToolRectFill);
			ImGui::SetItemTooltip("Filled Rectangle (%s)\nCtrl+Shift+Drag while drawing", keymap.Label(Command::ToolRectFill));
			DrawRectIcon(true);

			if (ImGui::Selectable("S", editor.tool == Tool::Select, 0, ImVec2(32, 32))) out.set((size_t)Command::ToolSelect);
			ImGui::SetItemTooltip("Select (%s)", keymap.Label(Command::ToolSelect));

			ImGui::PopStyleVar();
		}

		ImGui::End();
	}

private:
	static void DrawRectIcon(bool fill) {
		ImVec2 min = ImGui::GetItemRectMin();
		ImVec2 max = ImGui::GetItemRectMax();

		min.x += 10; min.y += 10;
		max.x -= 10; max.y -= 10;

		ImU32 color = ImGui::GetColorU32(ImGuiCol_Text);

		if (fill) ImGui::GetWindowDrawList()->AddRectFilled(min, max, color);
		else ImGui::GetWindowDrawList()->AddRect(min, max, color, 0.f, 0, 1.5f);
	}
};