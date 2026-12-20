#pragma once

#include <glad/glad.h>

struct RenderFBO {
	GLuint fbo = 0;
	GLuint tex = 0;
	int width = 0;
	int height = 0;

	RenderFBO() = default;
	RenderFBO(const RenderFBO&) = delete;
	RenderFBO& operator=(const RenderFBO&) = delete;

	void Resize(int w, int h);
	bool IsReady() const;
	void Bind() const;
	static void Unbind();

	~RenderFBO();
};