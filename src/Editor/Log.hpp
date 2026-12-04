#pragma once

// Time-Stamped message (info, warning, error) shown in console panel
// Console 패널에서 보이는 타임 스탬프 메시지

#include <string>
#include <vector>
#include <format>
#include <SDL3/SDL.h>

struct Log {
	enum class Level {
		Info, Warning, Error
	};

	struct Entry {
		Level level;
		std::string time;
		std::string text;
	};

	std::vector<Entry> entries;

	void Add(Level lv, std::string text) {
		SDL_Time now;
		std::string time;

		if (SDL_GetCurrentTime(&now)) {
			SDL_DateTime dt;
			if (SDL_TimeToDateTime(now, &dt, true)) {
				time = std::format("{:02}:{:02}:{:02}", dt.hour, dt.minute, dt.second);
			}
		}
		entries.push_back({ lv, time, text });
	}

	void Info(std::string t) { Add(Level::Info, std::move(t)); }
	void Warning(std::string t) { Add(Level::Warning, std::move(t)); }
	void Error(std::string t) { Add(Level::Error, std::move(t)); }
	void Clear() { entries.clear(); }
};