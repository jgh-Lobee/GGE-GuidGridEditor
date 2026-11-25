#include "Shader.h"

#include <SDL3/SDL.h>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace {
	std::string ReadFile(const std::string& path) {
		std::string fullPath = std::string(SDL_GetBasePath()) + path;
		
		std::ifstream file(fullPath);

		if (!file) {
			throw std::runtime_error("Cannot open Shader: " + fullPath);
		}

		std::stringstream ss;
		ss << file.rdbuf();

		return ss.str();
	}

	GLuint Compile(GLenum type, const std::string& source, const std::string& path) {
		GLuint s = glCreateShader(type);

		const char* p = source.c_str();

		glShaderSource(s, 1, &p, nullptr);
		glCompileShader(s);

		GLint ok = 0;
		glGetShaderiv(s, GL_COMPILE_STATUS, &ok);

		if (!ok) {
			char log[1024];
			glGetShaderInfoLog(s, sizeof(log), nullptr, log);

			glDeleteShader(s);
			throw std::runtime_error(path + "\n" + log);
		}

		return s;
	}
}

GLuint Shader::Load(const std::string& vertPath, const std::string& fragPath)
{
	GLuint vs = Compile(GL_VERTEX_SHADER, ReadFile(vertPath), vertPath);
	GLuint fs = Compile(GL_FRAGMENT_SHADER, ReadFile(fragPath), fragPath);

	GLuint program = glCreateProgram();
	glAttachShader(program, vs);
	glAttachShader(program, fs);
	glLinkProgram(program);
	glDeleteShader(vs);
	glDeleteShader(fs);

	GLint ok = 0;

	glGetProgramiv(program, GL_LINK_STATUS, &ok);

	if (!ok) {
		char log[1024];
		glGetProgramInfoLog(program, sizeof(log), nullptr, log);

		glDeleteProgram(program);

		throw std::runtime_error(std::string("Link Failed\n") + log);
	}

	return program;
}
