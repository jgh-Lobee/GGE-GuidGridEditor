#pragma once

#include <glm/glm.hpp>
#include <cstdlib>

namespace Bresenham {
	template<class F>
	void ForEachCellOnLine(glm::ivec2 a, glm::ivec2 b, F&& f) {
		int dx = std::abs(b.x - a.x), nx = a.x < b.x ? 1 : - 1;
		int dy = -std::abs(b.y - a.y), ny = a.y < b.y ? 1 : - 1;

		int error = dx + dy;
		while (1) {
			f(a);
			if (a == b) break;
			int e2 = 2 * error;

			if (e2 >= dy) {
				error += dy;
				a.x += nx;
			}
			if (e2 <= dx) {
				error += dx;
				a.y += ny;
			}
		}
	}

}