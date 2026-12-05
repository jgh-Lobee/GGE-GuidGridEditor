#include "TextureCache.hpp"
#include "IO/FileIO.hpp"

#include <SDL3/SDL.h>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_NO_STDIO
#define STBI_MAX_DIMENSIONS 8192

#include <stb_image.h>

Texture TextureCache::GetTexture(const std::filesystem::path& path)
{
    auto u8 = path.u8string();
    
    std::string key(reinterpret_cast<const char*>(u8.data()), u8.size());

    if (auto it = cache.find(key); it != cache.end()) {
        return it->second;
    }

    std::string bytes;
    
    try {
        bytes = FileIO::Read(path);
    }
	catch (const std::exception&) {
		cache[key] = {};
		return {};
	}

    int w = 0, h = 0, n = 0;
    unsigned char* pixels = stbi_load_from_memory(reinterpret_cast<const stbi_uc*>(bytes.data()), (int)bytes.size(), &w, &h, &n, 4);

    if (!pixels) {
        cache[key] = {};
        return {};
    }

    GLuint tex = 0;

    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    stbi_image_free(pixels);

    Texture t;
    t.id = tex;
    t.width = w;
    t.height = h;

    cache[key] = t;

    return t;
}

void TextureCache::Clear()
{
    for (auto [key, texture] : cache) {
        if (texture.id) {
            glDeleteTextures(1, &texture.id);
        }
    }

    cache.clear();
}
