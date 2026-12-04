#pragma once

// 2D orthographic camera. Pan, zoom, screen <-> world conversion
// 2D 카메라. 카메라 이동, 줌, 화면 <-> 월드 좌표 변환

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <cmath>

struct Camera {
	static constexpr float ZoomStep = 1.1f;
	static constexpr float MinZoom = 2.f;
	static constexpr float MaxZoom = 512.f;

	glm::vec2 offset{ 0.0f };
	float zoom = 32.f;

	glm::mat4 ViewProjection(int width, int height) const {
		glm::vec2 half = glm::vec2(width, height) * 0.5f / zoom;

		return glm::ortho(offset.x - half.x, offset.x + half.x, offset.y - half.y, offset.y + half.y);
	}

	glm::vec2 ScreenToWorld(glm::vec2 mouse, int width, int height) const {
		mouse.y = height - mouse.y;

		return (mouse - glm::vec2(width, height) * 0.5f) / zoom + offset;
	}

	void Panning(glm::vec2 delta) {
		offset.x -= delta.x / zoom;
		offset.y -= -delta.y / zoom;
	}

	void Zooming(glm::vec2 mouse, float amount, int w, int h) {
		glm::vec2 before = ScreenToWorld(mouse, w, h);

		zoom = glm::clamp(zoom * std::pow(ZoomStep, amount), MinZoom, MaxZoom);

		glm::vec2 after = ScreenToWorld(mouse, w, h);

		offset += before - after;
	}

	void CenterOn(glm::vec2 world) {
		offset = world;
	}
};