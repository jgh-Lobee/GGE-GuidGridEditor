#pragma once

#include <glad/glad.h>
#include <string>

namespace Shader {
	GLuint Load(const std::string& vertPath, const std::string& fragPath);
}