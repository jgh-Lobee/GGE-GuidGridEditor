#pragma once

// Commands and shortcuts
// 입력 커맨드와 단축키

#include <bitset>
#include <imgui.h>
#include <imgui_internal.h>
#include <vector>

enum class Command {
	New, Open, Save, SaveAs, 
	Undo, Redo, ToggleThumbnails, MapSettings,
	Exit,
	ToolDraw, ToolErase, ToolRect, ToolRectFill, ToolSelect, ToolMove,
	ReloadCatalog,
	Delete, SelectAll, ClearSelection,
	Up, Down, Right, Left,
	Count,
};

using Commands = std::bitset<(size_t)Command::Count>;

struct KeyBinding {
	Command cmd;
	ImGuiKeyChord chord;
	bool repeat = false;
};

struct KeyMap {
	std::vector<KeyBinding> bindings = {
		{ Command::Save, ImGuiMod_Ctrl | ImGuiKey_S },
		{ Command::SaveAs, ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S },
		{ Command::New, ImGuiMod_Ctrl | ImGuiKey_N },
		{ Command::Open, ImGuiMod_Ctrl | ImGuiKey_O },
		{ Command::Undo, ImGuiMod_Ctrl | ImGuiKey_Z },
		{ Command::Redo, ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z },
		{ Command::Redo, ImGuiMod_Ctrl | ImGuiKey_Y },
		{ Command::ToggleThumbnails, ImGuiMod_Ctrl | ImGuiKey_T },
		{ Command::MapSettings, ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_M },
		{ Command::ToolDraw, ImGuiKey_B },
		{ Command::ToolErase, ImGuiKey_E },
		{ Command::ToolRect, ImGuiKey_R },
		{ Command::ToolRectFill, ImGuiMod_Shift | ImGuiKey_R },
		{ Command::ToolSelect, ImGuiKey_S },
		{ Command::ToolMove, ImGuiKey_M },
		{ Command::Delete, ImGuiKey_Delete },
		{ Command::ReloadCatalog, ImGuiKey_F5 },
		{ Command::SelectAll, ImGuiMod_Ctrl | ImGuiKey_A },
		{ Command::ClearSelection, ImGuiKey_Escape },
		{ Command::Up, ImGuiKey_UpArrow },
		{ Command::Down, ImGuiKey_DownArrow },
		{ Command::Right, ImGuiKey_RightArrow },
		{ Command::Left, ImGuiKey_LeftArrow }
	};

	void Poll(Commands& out) const {
		if (ImGui::GetTopMostPopupModal()) return;

		bool typing = ImGui::GetIO().WantTextInput;

		for (const auto& b : bindings) {
			bool hasMod = (b.chord & (ImGuiMod_Ctrl | ImGuiMod_Alt)) != 0;

			ImGuiInputFlags f = ImGuiInputFlags_RouteGlobal;
			if (b.repeat) f |= ImGuiInputFlags_Repeat;

			bool fired = ImGui::Shortcut(b.chord, f);

			if (fired && !(typing && !hasMod)) {
				out.set((size_t)b.cmd);
			}
		}
	}

	const char* Label(Command c) const {
		for (const auto& b : bindings) {
			if (b.cmd == c) return ImGui::GetKeyChordName(b.chord);
		}
		return nullptr;
	}
};