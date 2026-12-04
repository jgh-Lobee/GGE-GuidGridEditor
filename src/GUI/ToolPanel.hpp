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

			if (ImGui::Selectable("S", editor.tool == Tool::Select, 0, ImVec2(32, 32))) out.set((size_t)Command::ToolSelect);
			ImGui::SetItemTooltip("Select (%s)", keymap.Label(Command::ToolSelect));

			ImGui::PopStyleVar();
		}

		ImGui::End();
	}
};