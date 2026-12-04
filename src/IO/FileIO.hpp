#pragma once

// Read and write files with UTF8
// UTF8 형식으로 파일을 읽고 씀

#include "Utf8.hpp"

#include <filesystem>
#include <SDL3/SDL.h>
#include <string>
#include <string_view>
#include <stdexcept>

namespace FileIO
{
	inline std::string Read(const std::filesystem::path& path) {
		std::string name = Utf8::FromPath(path);

		size_t size = 0;
		void* data = SDL_LoadFile(name.c_str(), &size);
		if (!data) throw std::runtime_error(std::string("Cannot read file: ") + SDL_GetError());

		std::string bytes(static_cast<const char*>(data), size);
		SDL_free(data);

		return bytes;
	}

	inline void Write(const std::filesystem::path& path, const std::string_view bytes) {
		std::filesystem::path tmp = path;
		tmp += ".tmp";

		if (!SDL_SaveFile(Utf8::FromPath(tmp).c_str(), bytes.data(), bytes.size())) {
			throw std::runtime_error(std::string("Cannot write file: ") + SDL_GetError());
		}

		if (!SDL_RenamePath(Utf8::FromPath(tmp).c_str(), Utf8::FromPath(path).c_str())) {
			std::string error = SDL_GetError();
			SDL_RemovePath(Utf8::FromPath(tmp).c_str());

			throw std::runtime_error("Cannot replace file: " + error);
		}
	}
}