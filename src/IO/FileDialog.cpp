#include "FileDialog.hpp"

#include <nfd.h>
#include <nfd_sdl3.h>

std::optional<std::filesystem::path> FileDialog::OpenGridMapDialog(SDL_Window* window)
{
	nfdu8filteritem_t filters[] = { { "GridMap", "gridmap" } };

	nfdopendialogu8args_t args{};
	args.filterList = filters;
	args.filterCount = 1;

	NFD_GetNativeWindowFromSDLWindow(window, &args.parentWindow);
	
	nfdu8char_t* outpath = nullptr;
	nfdresult_t res = NFD_OpenDialogU8_With(&outpath, &args);

	if (res == NFD_CANCEL) return std::nullopt;
	if (res == NFD_ERROR) throw std::runtime_error("Open dialog failed: " + std::string(NFD_GetError()));

	std::filesystem::path p(reinterpret_cast<const char8_t*>(outpath));
	NFD_FreePath(outpath);
	return p;
}

std::optional<std::filesystem::path> FileDialog::SaveGridMapDialog(SDL_Window* window, const std::filesystem::path& current)
{
	nfdu8filteritem_t filters[] = { { "GridMap", "gridmap" } };

	nfdsavedialogu8args_t args{};
	args.filterList = filters;
	args.filterCount = 1;

	std::u8string dir = current.parent_path().u8string();
	std::u8string name = current.filename().u8string();

	if (!current.empty()) {
		args.defaultPath = reinterpret_cast<const nfdu8char_t*>(dir.c_str());
		args.defaultName = reinterpret_cast<const nfdu8char_t*>(name.c_str());
	}

	NFD_GetNativeWindowFromSDLWindow(window, &args.parentWindow);

	nfdu8char_t* outpath = nullptr;
	nfdresult_t res = NFD_SaveDialogU8_With(&outpath, &args);

	if (res == NFD_CANCEL) return std::nullopt;
	if (res == NFD_ERROR) throw std::runtime_error("Save dialog failed: " + std::string(NFD_GetError()));

	std::filesystem::path p(reinterpret_cast<const char8_t*>(outpath));
	NFD_FreePath(outpath);

	if (p.extension() != ".gridmap") p += ".gridmap";
	return p;
}
