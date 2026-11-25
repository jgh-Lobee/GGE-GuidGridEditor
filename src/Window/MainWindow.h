#pragma once

#include <SDL3/SDL.h>

class MainWindow {
public :
	MainWindow();
	MainWindow(const MainWindow&) = delete;

	MainWindow& operator =(const MainWindow&) = delete;
	~MainWindow();

	void Present();

	void GetWindowPixelSize(int& width, int& height);
	SDL_Window* GetSDLWindow() const;
	SDL_GLContext GetSDLGLContext() const;

private:
	SDL_Window* window = nullptr;
	SDL_GLContext glContext = nullptr;
};