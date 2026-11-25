#pragma once

#include <nfd.h>
#include <stdexcept>

struct NFDGuard {
	NFDGuard() {
		if (NFD_Init() != NFD_OKAY) throw std::runtime_error(NFD_GetError());
	}

	~NFDGuard() {
		NFD_Quit();
	}

	NFDGuard(const NFDGuard&) = delete;
	NFDGuard& operator =(const NFDGuard&) = delete;

};