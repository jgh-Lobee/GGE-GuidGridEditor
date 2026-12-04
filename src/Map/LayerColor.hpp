#pragma once

// Default color for layer index (golden-ratio hue steps)
// 각 레이어에게 부여할 기본 색상 설정

#include <glm/glm.hpp>

inline glm::vec3 HsvToRgb(float h, float s, float v) {
	glm::vec3 k = glm::fract(glm::vec3(h) + glm::vec3(1.f, 2.f / 3.f, 1.f / 3.f)) * 6.f - 3.f;

	glm::vec3 rgb = glm::clamp(glm::abs(k) - 1.f, 0.f, 1.f);

	return v * glm::mix(glm::vec3(1.f), rgb, s);
}

inline glm::vec4 DefaultLayerColor(int index) {
	float h = glm::fract(0.6f + index * 0.618034f);

	return glm::vec4(HsvToRgb(h, 0.6f, 1.f), 1.f);
}