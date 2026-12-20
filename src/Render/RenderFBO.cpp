#include "RenderFBO.hpp"

RenderFBO::~RenderFBO()
{
	glDeleteFramebuffers(1, &fbo);
	glDeleteTextures(1, &tex);
}

void RenderFBO::Resize(int w, int h)
{
	if (w <= 0 || h <= 0) return;
	if (fbo != 0 && width == w && height == h) return;

	width = w;
	height = h;

	if (fbo == 0) glGenFramebuffers(1, &fbo);
	if (tex != 0) glDeleteTextures(1, &tex);

	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	glBindTexture(GL_TEXTURE_2D, 0);

	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

bool RenderFBO::IsReady() const
{
	return fbo != 0 && tex != 0;
}

void RenderFBO::Bind() const
{
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glViewport(0, 0, width, height);
}

void RenderFBO::Unbind()
{
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

