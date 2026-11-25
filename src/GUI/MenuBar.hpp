#pragma once
#include <imgui.h>

struct MenuAction {
	bool newfile = false;
	bool open = false;
	bool exit = false;
	bool save = false;
	bool saveas = false;
	bool undo = false;
	bool redo = false;
};

struct MenuBar {
	MenuAction Draw(bool hasDocument, bool canUndo, bool canRedo, bool& showThumbnails) {
		MenuAction ma;

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N, ImGuiInputFlags_RouteGlobal)) {
			ma.newfile = true;
		}

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O, ImGuiInputFlags_RouteGlobal)){
			ma.open = true;
		}

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S, ImGuiInputFlags_RouteGlobal)) {
			ma.save = true;
		}

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_S, ImGuiInputFlags_RouteGlobal)) {
			ma.saveas = true;
		}

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal)) {
			ma.undo = true;
		}

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiMod_Shift | ImGuiKey_Z, ImGuiInputFlags_RouteGlobal)) {
			ma.redo = true;
		}

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_Y, ImGuiInputFlags_RouteGlobal)) {
			ma.redo = true;
		}

		if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_T, ImGuiInputFlags_RouteGlobal)) {
			showThumbnails = !showThumbnails;
		}

		if (ImGui::BeginMainMenuBar()) {
			if (ImGui::BeginMenu("File")) {
				if (ImGui::MenuItem("New...", "Ctrl+N")) {
					ma.newfile = true;
				}
				if (ImGui::MenuItem("Open...", "Ctrl+O")) {
					ma.open = true;
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Save", "Ctrl+S", false, hasDocument)) {
					ma.save = true;
				}

				if (ImGui::MenuItem("Save As...", "Ctrl+Shift+S", false, hasDocument)) {
					ma.saveas = true;
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Exit")) {
					ma.exit = true;
				}
				ImGui::EndMenu();

			}

			if (ImGui::BeginMenu("Edit")) {
				if (ImGui::MenuItem("Undo", "Ctrl+Z", false, canUndo)) {
					ma.undo = true;
				}

				ImGui::Separator();

				if (ImGui::MenuItem("Redo", "Ctrl+Shift+Z, Ctrl+Y", false, canRedo)) {
					ma.redo = true;
				}

				ImGui::EndMenu();
			}

			if (ImGui::BeginMenu("View")) {
				ImGui::MenuItem("Thumbnails", "Ctrl+T", &showThumbnails);
				ImGui::EndMenu();
			}

			ImGui::EndMainMenuBar();
		}

		return ma;
	}
};
