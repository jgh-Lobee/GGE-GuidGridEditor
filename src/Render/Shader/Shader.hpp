#pragma once

// Loads and links a GLSL program
// 셰이더 파일을 읽어 컴파일 후 프로그램에 연결

#include <glad/glad.h>
#include <string>

namespace Shader {
	GLuint Load(const std::string& vertPath, const std::string& fragPath);
}