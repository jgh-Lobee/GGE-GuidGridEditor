#pragma once

// Colors and alpha values shared by CellRenderer and editor tools
// CellRenderer와 편집 도구가 같이 쓰는 색, 투명도 상수

#include <glm/glm.hpp>

struct CellStyle {
	static constexpr float PREVIEW_ALPHA = 0.5f; // place preview, move ghost
	static constexpr float ERASE_HOVER_ALPHA = 0.3f; // instance under the mouse in Erase tool
	static constexpr float UNSELECTED_ALPHA = 0.35f; // layers other than the selected one

	static constexpr glm::vec4 BLOCKED_COLOR{ 1.f, 0.2f, 0.2f, PREVIEW_ALPHA }; // can't place, overlapped, erase target
	static constexpr glm::vec4 SELECTION_COLOR{ 1.f, 1.f, 0.2f, 1.f };
};
