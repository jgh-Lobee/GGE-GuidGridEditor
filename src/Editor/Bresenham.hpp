#pragma once

// Bresenham's line algorithm. Visit every cell on a straight line between cells. Fill gap when mouse moves fast while drawing.
// 브레젠험 직선 알고리즘. 그리는 도중 마우스가 빠르게 움직일 때 틈이 생기는 것을 방지하기 위해 두 셀 사이를 모두 방문해서 채움.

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