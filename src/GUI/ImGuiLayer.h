#pragma once

#include <SDL3/SDL.h>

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
};