#pragma once

// Console window. Lists the log.
// 콘솔창. 로그 내용을 띄움

#include "Editor/Log.hpp"

#include <imgui.h>

struct ConsolePanel {
	bool open = false;

	void Draw(Log& log) {
		if (!open) return;

		if (ImGui::Begin("Console", &open)) {
			if (ImGui::Button("Clear")) log.Clear();

			ImGui::Separator();

			if (ImGui::BeginChild("##Log")) {
				bool bottom = ImGui::GetScrollY() >= ImGui::GetScrollMaxY();

				for (const auto& e : log.entries) {
					ImGui::Text("[%s] %s", e.time.c_str(), e.text.c_str());
				}

				if (bottom) ImGui::SetScrollHereY(1.f);
			}
			ImGui::EndChild();
		}
		ImGui::End();
	}
};