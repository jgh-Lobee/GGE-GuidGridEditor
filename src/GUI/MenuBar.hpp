#pragma once
#include <imgui.h>
#include "Input/KeyMap.hpp"

struct MenuBar {
	void Draw(const KeyMap& keymap, bool hasDocument, bool canUndo, bool canRedo, bool& showThumbnails, Commands& out) {
		if (ImGui::BeginMainMenuBar()) {
			if (ImGui::BeginMenu("File")) {
				if (ImGui::MenuItem("New...", keymap.Label(Command::New))) {
					out.set((size_t)Command::New);
				}
				if (ImGui::MenuItem("Open...", keymap.Label(Command::Open))) {
					out.set((size_t)Command::Open);
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Save", keymap.Label(Command::Save), false, hasDocument)) {
					out.set((size_t)Command::Save);
				}

				if (ImGui::MenuItem("Save As...", keymap.Label(Command::SaveAs), false, hasDocument)) {
					out.set((size_t)Command::SaveAs);
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Reload Catalog", keymap.Label(Command::ReloadCatalog), false, hasDocument)) {
					out.set((size_t)Command::ReloadCatalog);
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Exit")) {
					out.set((size_t)Command::Exit);
				}
				ImGui::EndMenu();

			}

			if (ImGui::BeginMenu("Edit")) {
				if (ImGui::MenuItem("Undo", keymap.Label(Command::Undo), false, canUndo)) {
					out.set((size_t)Command::Undo);
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Redo", keymap.Label(Command::Redo), false, canRedo)) {
					out.set((size_t)Command::Redo);
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Map Setting...", keymap.Label(Command::MapSettings), false, hasDocument)) {
					out.set((size_t)Command::MapSettings);
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("View")) {
				if (ImGui::MenuItem("Thumbnails", keymap.Label(Command::ToggleThumbnails), showThumbnails)) {
					out.set((size_t)Command::ToggleThumbnails);
				}
				ImGui::EndMenu();
			}

			ImGui::EndMainMenuBar();
		}
	}
};
