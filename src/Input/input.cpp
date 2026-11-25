#include "input.hpp"

#include <iostream>

void InputManager::HandleInputEvents(const SDL_Event& event)
{
	switch (event.type) {
		case SDL_EVENT_KEY_DOWN:
		case SDL_EVENT_KEY_UP:
			HandleKeyboard(event.key);
			break;

		case SDL_EVENT_MOUSE_MOTION:
		case SDL_EVENT_MOUSE_WHEEL:
		case SDL_EVENT_MOUSE_BUTTON_DOWN:
		case SDL_EVENT_MOUSE_BUTTON_UP:
			HandleMouse(event);
			break;
	}
}

bool InputManager::IsKeyPressed(SDL_Keycode key) const
{
	auto it = keys.find(key);
	return (it != keys.end()) && it->second;
}

bool InputManager::IsMousePressed(Uint8 mouse) const
{
	auto it = mousebuttons.find(mouse);
	return (it != mousebuttons.end()) && it->second;
}

glm::vec2 InputManager::GetMouseDelta() const
{
	return mouseDelta;
}

float InputManager::GetWheel() const
{
	return wheel;
}

void InputManager::BeginFrame()
{
	mouseDelta.x = 0;
	mouseDelta.y = 0;
	wheel = 0.f;
}

void InputManager::HandleKeyboard(const SDL_KeyboardEvent& keyEvent)
{
	if (keyEvent.repeat != 0) return;

	keys[keyEvent.key] = (keyEvent.type == SDL_EVENT_KEY_DOWN);
}

void InputManager::HandleMouse(const SDL_Event& event)
{
	if (event.type == SDL_EVENT_MOUSE_MOTION) {
		mousePos = { event.motion.x, event.motion.y };
		
		mouseDelta.x += event.motion.xrel;
		mouseDelta.y += event.motion.yrel;
	}
	else if (event.type == SDL_EVENT_MOUSE_WHEEL) {
		wheel += event.wheel.y;
	}
	else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP || event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
		mousebuttons[event.button.button] = (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
	}
}
