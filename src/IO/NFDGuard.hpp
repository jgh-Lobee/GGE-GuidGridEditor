#pragma once

// Keep nativefiledialog initialized for the lifetime of program.
// 프로그램 실행 중 nativefiledialog 초기화를 유지

#include <nfd.h>
#include <stdexcept>

struct NFDGuard {
	NFDGuard() {
		if (NFD_Init() != NFD_OKAY) throw std::runtime_error("File dialog init failed: " + std::string(NFD_GetError()));
	}

	~NFDGuard() {
		NFD_Quit();
	}

	NFDGuard(const NFDGuard&) = delete;
	NFDGuard& operator =(const NFDGuard&) = delete;

};