#pragma once

#include <filesystem>
#include <string>
#include <string_view>

// Convert when a path meets a string for UTF-8
// UTF-8을 유지하기 위해 string을 변환

namespace Utf8 {
	inline std::string FromPath(const std::filesystem::path& p) {
		std::u8string s = p.u8string();

		return std::string(reinterpret_cast<const char*>(s.data()), s.size());
	}

	inline std::filesystem::path ToPath(std::string_view s) {
		return std::filesystem::path(std::u8string(reinterpret_cast<const char8_t*>(s.data()), s.size()));
	}
}
