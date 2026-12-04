#pragma once

// Mouse and keyboard states
// 마우스, 키보드 상태 확인

#include <SDL3/SDL.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include <unordered_map>

class InputManager {
public:
	void HandleInputEvents(const SDL_Event& event);

	bool IsKeyPressed(SDL_Keycode key) const;
	bool IsMousePressed(Uint8 mouse) const;

	glm::vec2 GetMousePosition() const { return mousePos; }
	glm::vec2 GetMouseDelta() const;
	float GetWheel() const;


	void BeginFrame();

private:
	void HandleKeyboard(const SDL_KeyboardEvent& keyEvent);
	void HandleMouse(const SDL_Event& event);

	std::unordered_map<SDL_Keycode, bool> keys;
	std::unordered_map<Uint8, bool> mousebuttons;

	glm::vec2 mousePos{ 0, 0 };
	glm::vec2 mouseDelta{ 0, 0 };
	float wheel = 0;
};