#pragma once

// Load Thumbnail images into GL texture
// 썸네일 이미지를 GL 텍스쳐로 불러옴

#include <filesystem>
#include <glad/glad.h>
#include <string>
#include <unordered_map>

struct Texture {
	GLuint id = 0;
	int width = 0;
	int height = 0;
};

struct TextureCache {
	Texture GetTexture(const std::filesystem::path& path);
	void Clear();

private:
	std::unordered_map<std::string, Texture> cache;
};