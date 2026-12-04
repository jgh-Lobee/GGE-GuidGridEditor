#include "MainWindow.hpp"

#include <glad/glad.h>
#include <stdexcept>

MainWindow::MainWindow() {

	if (!SDL_Init(SDL_INIT_VIDEO)) {
		throw std::runtime_error("SDL init failed: " + std::string(SDL_GetError()));
	}

	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);

	window = SDL_CreateWindow("GGE", 1600, 900, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED);

	if (!window) {
		throw std::runtime_error("Window creation failed: " + std::string(SDL_GetError()));
	}

	glContext = SDL_GL_CreateContext(window);

	if (!glContext) {
		throw std::runtime_error("OpenGL 3.3 context creation failed: " + std::string(SDL_GetError()));
	}

	if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(SDL_GL_GetProcAddress))) {
		throw std::runtime_error("OpenGL load failed");
	}
}

MainWindow::~MainWindow() {
	if (glContext) SDL_GL_DestroyContext(glContext);
	if (window) SDL_DestroyWindow(window);
	SDL_Quit();
}

void MainWindow::Present()
{
	SDL_GL_SwapWindow(window);
}

void MainWindow::GetWindowPixelSize(int& width, int& height)
{
	int w, h;
	SDL_GetWindowSizeInPixels(window, &w, &h);

	width = w;
	height = h;
}

SDL_Window* MainWindow::GetSDLWindow() const
{
	return window;
}

SDL_GLContext MainWindow::GetSDLGLContext() const
{ 
	return glContext;
}
