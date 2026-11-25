#pragma once

#include <optional>
#include <filesystem>
#include <SDL3/SDL.h>
#include <nlohmann/json.hpp>

namespace FileDialog {
	std::optional<std::filesystem::path> OpenGridMapDialog(SDL_Window* window);
	std::optional<std::filesystem::path> SaveGridMapDialog(SDL_Window* window, const std::filesystem::path& current);
};