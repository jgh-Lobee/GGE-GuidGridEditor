#pragma once

// Set up Dear ImGui and wraps its frame calls
// Dear ImGui 설정. 프레임마다 호출하는 함수를 감쌈

#include <SDL3/SDL.h>
#include <string>

class ImGuiLayer {
public:
	ImGuiLayer(SDL_Window* window, SDL_GLContext ctx);

	ImGuiLayer(const ImGuiLayer&) = delete;
	ImGuiLayer& operator =(const ImGuiLayer&) = delete;

	~ImGuiLayer();

	void ProcessEvent(const SDL_Event& event);
	void BeginFrame();
	void DrawRender();
	bool WantMouse() const;
	bool WantKeyboard() const;

private:
	std::string iniPath;
};