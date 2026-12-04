#include "ImGuiLayer.hpp"
#include "IO/Utf8.hpp"

#include <imgui_impl_sdl3.h>
#include <imgui_impl_opengl3.h>

#include <filesystem>
#include <string>
#include <vector>

namespace {
	constexpr float FontSize = 16.f;

	std::vector<std::string> KoreanFontCandidates() {
		std::vector<std::string> fonts;

		if (const char* windir = SDL_getenv("WINDIR")) {
			fonts.push_back(std::string(windir) + "/Fonts/malgun.ttf");
		}

		fonts.push_back("/System/Library/Fonts/AppleSDGothicNeo.ttc");
		fonts.push_back("/usr/share/fonts/truetype/nanum/NanumGothic.ttf");
		fonts.push_back("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc");
		fonts.push_back("/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc");

		return fonts;
	}

	void LoadFont(ImGuiIO& io) {
		for (const std::string& f : KoreanFontCandidates()) {
			std::error_code ec;
			if (!std::filesystem::exists(Utf8::ToPath(f), ec)) continue;

			if (io.Fonts->AddFontFromFileTTF(f.c_str(), FontSize)) {
				ImGui::GetStyle().FontSizeBase = FontSize;
				return;
			}
		}

		io.Fonts->AddFontDefault();
	}
}

ImGuiLayer::ImGuiLayer(SDL_Window* window, SDL_GLContext ctx)
{
	IMGUI_CHECKVERSION();
	
	ImGui::CreateContext();

	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;


	if (char* pref = SDL_GetPrefPath("GGE", "GuidGridEditor")) {
		iniPath = std::string(pref) + "imgui.ini";
		SDL_free(pref);
		io.IniFilename = iniPath.c_str();
	}

	ImGui::StyleColorsDark();

	LoadFont(io);

	ImGui_ImplSDL3_InitForOpenGL(window, ctx);
	ImGui_ImplOpenGL3_Init("#version 330");
}

ImGuiLayer::~ImGuiLayer()
{
	ImGui_ImplOpenGL3_Shutdown();
	ImGui_ImplSDL3_Shutdown();
	ImGui::DestroyContext();
}

void ImGuiLayer::ProcessEvent(const SDL_Event& event)
{
	ImGui_ImplSDL3_ProcessEvent(&event);
}

void ImGuiLayer::BeginFrame()
{
	ImGui_ImplOpenGL3_NewFrame();
	ImGui_ImplSDL3_NewFrame();
	ImGui::NewFrame();
}

void ImGuiLayer::DrawRender()
{
	ImGui::Render();
	ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

bool ImGuiLayer::WantMouse() const
{
	return ImGui::GetIO().WantCaptureMouse;
}

bool ImGuiLayer::WantKeyboard() const
{
	return ImGui::GetIO().WantCaptureKeyboard;
}
