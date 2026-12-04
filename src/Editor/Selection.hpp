#pragma once

// Selected instances, stored as layer index -> instance indices
// 선택된 셀 구조체. 레이어 인덱스 -> 셀 인덱스 로 저장

#include <vector>
#include <map>
#include <algorithm>

struct Selection {	
	std::map<int, std::vector<int>> items;

	void Clear() {
		items.clear();
	}

	bool IsEmpty() const {
		return items.empty();
	}

	bool Contains(int layer, int i) const {
		auto it = items.find(layer);
		if (it == items.end()) return false;

		return std::find(it->second.begin(), it->second.end(), i) != it->second.end();
	}

	void Replace(std::map<int, std::vector<int>> found) {
		items = std::move(found);
	}

	void Add(const std::map<int, std::vector<int>>& found) {
		for (const auto& [l, v] : found) {
			if (v.empty()) continue;

			for (int n : v) {
				if (!Contains(l, n)) {
					items[l].push_back(n);
				}
			}
		}
	}
};