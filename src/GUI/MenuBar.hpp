#pragma once

// Main Menu Bar.
// 메인 메뉴 바.

#include <imgui.h>
#include <span>
#include <SDL3/SDL_misc.h>

#include "Input/KeyMap.hpp"

struct WindowToggle {
	const char* name;
	bool* open;
};

struct MenuBar {
	bool requestResetLayout = false;

	void Draw(const KeyMap& keymap, bool hasDocument, bool canUndo, bool canRedo, bool& showThumbnails, bool& showGrid, bool& showOutlines, std::span<const WindowToggle> windows, Commands& out) {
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

				ImGui::MenuItem("Grid", nullptr, &showGrid);
				ImGui::MenuItem("Layer Outlines", nullptr, &showOutlines);

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Window")) {
				if (ImGui::MenuItem("Reset Layout")) {
					requestResetLayout = true;
				}

				ImGui::Separator();

				for (const auto& w : windows) {
					ImGui::MenuItem(w.name, nullptr, w.open);
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("Help")) {
				ImGui::TextDisabled("GGE " GGE_VERSION);

				ImGui::Separator();

				if (ImGui::MenuItem("Release")) {
					SDL_OpenURL("https://github.com/jgh-Lobee/GGE-GuidGridEditor/releases");
				}

				if (ImGui::MenuItem("Unity Package")) {
					SDL_OpenURL("https://github.com/jgh-Lobee/GGE_Package");
				}

				ImGui::EndMenu();
			}

			ImGui::EndMainMenuBar();
		}
	}
};
