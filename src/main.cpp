// Creates the window, renderers, panels, then runs the frame loop : input -> editor tools ->command (file, edit, view) -> render
// 윈도우, 렌더러, 패널을 생성하고 프레임 단위로 실행. 입력 -> 에디터 도구 -> 파일 관련 명령(파일, 편집, 보기) -> 렌더링

#include <SDL3/SDL_main.h>
#include <glad/glad.h>
#include <imgui_internal.h>

#include <memory>

#include "Window/MainWindow.hpp"

#include "IO/NFDGuard.hpp"
#include "IO/FileDialog.hpp"
#include "IO/GridMapIO.hpp"
#include "IO/Utf8.hpp"

#include "Camera/Camera.hpp"

#include "Render/GridRenderer/GridRenderer.hpp"
#include "Render/CellRenderer/CellRenderer.hpp"
#include "Render/TextureCache.hpp"

#include "Input/input.hpp"
#include "Input/KeyMap.hpp"

#include "GUI/ImGuiLayer.hpp"
#include "GUI/InfoPanel.hpp"
#include "GUI/InfoBar.hpp"
#include "GUI/LayerPanel.hpp"
#include "GUI/MenuBar.hpp"
#include "GUI/PalettePanel.hpp"
#include "GUI/WarningPanel.hpp"
#include "GUI/NewMapDialog.hpp"
#include "GUI/ToolPanel.hpp"
#include "GUI/MapSettingsDialog.hpp"
#include "GUI/ConsolePanel.hpp"
#include "GUI/NavigatorPanel.hpp"

#include "Map/Document.hpp"
#include "Map/Catalog.hpp"

#include "Editor/EditorState.hpp"
#include "Editor/PlaceTool.hpp"
#include "Editor/SelectTool.hpp"
#include "Editor/MovingTool.hpp"
#include "Editor/Log.hpp"

std::string GetElapsedTime(Uint64 start, Uint64 end) {
	Uint64 u = SDL_NS_TO_MS(end - start);
	
	return " (" + std::to_string(u) + "ms)";
}

static float GetMonitorRefreshRate(SDL_Window* window) {
	SDL_DisplayID id = window ? SDL_GetDisplayForWindow(window) : SDL_GetPrimaryDisplay();

	const SDL_DisplayMode* mode = SDL_GetCurrentDisplayMode(id);

	if (mode && mode->refresh_rate > 0.f) {
		return mode->refresh_rate;
	}

	return 60.f;
}

int ShowSavePrompt(SDL_Window* window, const char* message) {
	const SDL_MessageBoxButtonData buttons[] = {
		{ SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 2, "Cancel" },
		{ 0, 1, "Don't Save" },
		{ SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 0, "Save" },
	};

	std::string msg = std::string("You have unsaved changes. \nDo you want to save ") + message;

	const SDL_MessageBoxData data = {
		SDL_MESSAGEBOX_WARNING,
		window,
		"Unsaved Changes",
		msg.c_str(),
		SDL_arraysize(buttons),
		buttons,
		nullptr
	};

	int button = -1;

	if (!SDL_ShowMessageBox(&data, &button)) {

	}

	return button;
}

bool ConfirmDiscardChanges(SDL_Window* window, Document& doc, Log& log, const char* message) {
	if (!doc.dirty) return true;

	switch (ShowSavePrompt(window, message)) {
		case 0:
			try {
				doc.Save();
				return true;
			}
			catch (std::exception& e) {
				log.Error(std::string("Save failed: ") + e.what());
				std::string error = Utf8::FromPath(doc.path.filename()) + "\n" + e.what();

				SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Save failed", error.c_str(), window);
				return false;
			}
		case 1:
			return true;
		default:
			return false;
	}
}

int MovedIndex(int i, int from, int to) {
	if (i == from) return to;

	if (from < to && i > from && i <= to) return i - 1;
	if (to < from && i >= to && i < from) return i + 1;

	return i;
}

void BuildDefaultLayout(ImGuiID id) {
	ImGui::DockBuilderRemoveNode(id);
	ImGui::DockBuilderAddNode(id, (ImGuiDockNodeFlags)ImGuiDockNodeFlags_DockSpace | ImGuiDockNodeFlags_PassthruCentralNode);
	ImGui::DockBuilderSetNodeSize(id, ImGui::GetMainViewport()->WorkSize);

	ImGuiID center = id;
	ImGuiID right = ImGui::DockBuilderSplitNode(center, ImGuiDir_Right, 0.2f, nullptr, &center);
	ImGuiID rightbottom = ImGui::DockBuilderSplitNode(right, ImGuiDir_Down, 0.5f, nullptr, &right);
	ImGuiID bottom = ImGui::DockBuilderSplitNode(center, ImGuiDir_Down, 0.2f, nullptr, &center);

	ImGui::DockBuilderDockWindow("Layers", right);
	ImGui::DockBuilderDockWindow("Palette", rightbottom);
	ImGui::DockBuilderDockWindow("###Warnings", bottom);
	ImGui::DockBuilderDockWindow("Console", bottom);

	ImGui::DockBuilderFinish(id);
}

int main(int, char**) {
	try {
		Camera camera;

		InputManager input;

		InfoPanel infoPanel;
		InfoBar infoBar;
		LayerPanel layerPanel;
		PalettePanel palettePanel;
		WarningPanel warningPanel;
		ToolPanel toolPanel;
		NewMapDialog newDialog;
		MapSettingsDialog mapSettingsDialog;
		ConsolePanel consolePanel;

		NFDGuard nfd;

		MenuBar menuBar;

		Document doc;
		KeyMap keymap;
		Commands commands;

		EditorState editor;
		PlaceTool placeTool;
		SelectTool selectTool;
		MovingTool movingTool;
		Log log;

		std::unique_ptr<MainWindow> window = std::make_unique<MainWindow>();
		std::unique_ptr<GridRenderer> grid = std::make_unique<GridRenderer>();
		std::unique_ptr<CellRenderer> cell = std::make_unique<CellRenderer>();
		std::unique_ptr<TextureCache> texture = std::make_unique<TextureCache>();
		std::unique_ptr<ImGuiLayer> imgui = std::make_unique<ImGuiLayer>(window->GetSDLWindow(), window->GetSDLGLContext());

		NavigatorPanel navigatorPanel;

		bool hasDocument = false;

		bool running = true;

		int width, height;
		int currentCatalogVerision = -1;
		int prevLayer = -1;

		WindowToggle windows[] = {
			{ "Info", &infoPanel.open },
			{ "Layers", &layerPanel.open },
			{ "Palette", &palettePanel.open },
			{ "Navigator", &navigatorPanel.open },
			{ "Warnings", &warningPanel.open },
			{ "Console", &consolePanel.open },
		};

		auto Has = [&](Command c) {
			return commands.test((size_t)c);
		};

		std::optional<std::filesystem::path> pendingOpen;
		std::string title;


#pragma region Running

		const Uint64 frame = static_cast<Uint64>(1000000000.0 / GetMonitorRefreshRate(window->GetSDLWindow()));

		while (running) {

			Uint64 framestart = SDL_GetTicksNS();

			window->GetWindowPixelSize(width, height);

#pragma region Input

			SDL_Event event;
			input.BeginFrame();

			bool quitRequest = false;

			while (SDL_PollEvent(&event)) {
				imgui->ProcessEvent(event);

				if (event.type == SDL_EVENT_QUIT || event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) {
					quitRequest = true;

				}

				if (event.type == SDL_EVENT_DROP_FILE && event.drop.data) {
					pendingOpen = std::filesystem::path(reinterpret_cast<const char8_t*>(event.drop.data));
				}

				input.HandleInputEvents(event);
			}

#pragma endregion Input

#pragma region Update

			if (!imgui->WantMouse()) {
				if (input.IsMousePressed(SDL_BUTTON_MIDDLE)) {
					camera.Panning(input.GetMouseDelta());
				}

				if (input.GetWheel() != 0.f) {
					camera.Zooming(input.GetMousePosition(), input.GetWheel(), width, height);
				}

			}

			if (editor.selectedLayer != prevLayer) {
				editor.selection.Clear();
				prevLayer = editor.selectedLayer;
			}

			placeTool.Update(input, camera, width, height, imgui->WantMouse(), doc, editor);
			selectTool.Update(width, height, imgui->WantMouse(), input, editor, doc, camera);
			movingTool.Update(width, height, imgui->WantMouse(), input, editor, doc, camera);

			if (Has(Command::New) && ConfirmDiscardChanges(window->GetSDLWindow(), doc, log, "before creating a new file?")) {
				newDialog.Open(doc.source);
			}

			if (auto pa = newDialog.Created()) {
				std::filesystem::path start = doc.path.empty() ? std::filesystem::path("NewGridMap.gridmap") : doc.path.parent_path() / "NewGridMap.gridmap";
				std::optional<std::filesystem::path> p;

				try {
					p = FileDialog::SaveGridMapDialog(window->GetSDLWindow(), start);
				}
				catch (std::exception& e) {
					log.Error(std::string("Create failed: ") + e.what());
				}

				if (p){
					log.Info("Creating " + Utf8::FromPath(p->filename()) + "...");
					Uint64 s = SDL_GetTicksNS();

					try {
						GridMapIO::SaveGridMap(*p, GridMap{}, GridMapIO::NewSource(*pa));
						doc.OpenFile(*p);
						editor.selectedLayer = -1;
						editor.selectedAsset = -1;
						hasDocument = true;

						Uint64 e = SDL_GetTicksNS();
						std::string es = GetElapsedTime(s, e);
						log.Info("Created" + es);
					}
					catch (std::exception& e) {
						log.Error(std::string("Create failed: ") + e.what());

						std::string error = Utf8::FromPath(p->filename()) + "\n" + e.what();

						SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Create failed", error.c_str(), window->GetSDLWindow());
					}
				}
			}

			if (Has(Command::Exit)) {
				quitRequest = true;
			}

			if (quitRequest && ConfirmDiscardChanges(window->GetSDLWindow(), doc, log, "before exiting?")) {
				running = false;
			}

			if (Has(Command::Open)) {
				try {
					pendingOpen = FileDialog::OpenGridMapDialog(window->GetSDLWindow());
				}
				catch (std::exception& e) {
					log.Error(std::string("Open failed: ") + e.what());
				}
			}

			if (pendingOpen && !ConfirmDiscardChanges(window->GetSDLWindow(), doc, log, "before opening another file?")) {
				pendingOpen.reset();
			}

			if (pendingOpen && pendingOpen->extension() != ".gridmap") {

				std::string error = Utf8::FromPath(pendingOpen->filename()) + " is not a .gridmap file";
				SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Open failed", error.c_str(), window->GetSDLWindow());
				pendingOpen.reset();
			}

			if (pendingOpen) {
				log.Info("Opening " + Utf8::FromPath(pendingOpen->filename()) + "...");
				Uint64 s = SDL_GetTicksNS();

				try {
					doc.OpenFile(*pendingOpen);
					editor.selectedLayer = -1;
					editor.selectedAsset = -1;
					hasDocument = true;

					Uint64 e = SDL_GetTicksNS();
					std::string es = GetElapsedTime(s, e);
					log.Info("Opened" + es);
				}
				catch (const std::exception& e) {
					log.Error(std::string("Open failed: ") + e.what());

					std::string error = Utf8::FromPath(pendingOpen->filename()) + "\n" + e.what();

					SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Open failed", error.c_str(), window->GetSDLWindow());
				}

				pendingOpen.reset();
			}

			if (Has(Command::Save) && !doc.path.empty()) {
				log.Info("Saving " + Utf8::FromPath(doc.path.filename()) + "...");
				Uint64 s = SDL_GetTicksNS();
				 
				try {
					doc.Save();

					Uint64 e = SDL_GetTicksNS();
					std::string es = GetElapsedTime(s, e);
					log.Info("Saved" + es);
				}
				catch (std::exception& e) {
					log.Error(std::string("Save failed: ") + e.what());

					std::string error = Utf8::FromPath(doc.path.filename()) + "\n" + e.what();

					SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Save failed", error.c_str(), window->GetSDLWindow());
				}
			}

			if (Has(Command::SaveAs) && !doc.path.empty()) {
				try {
					auto p = FileDialog::SaveGridMapDialog(window->GetSDLWindow(), doc.path);
					
					if (p) {
						try {
							log.Info("Saving As " + Utf8::FromPath(p->filename()) + "...");
							Uint64 s = SDL_GetTicksNS();

							doc.SaveAs(*p);

							Uint64 e = SDL_GetTicksNS();
							std::string es = GetElapsedTime(s, e);
							log.Info("Saved" + es);
						}
						catch (std::exception& e) {
							log.Error(std::string("Save failed: ") + e.what());

							std::string error = Utf8::FromPath(p->filename()) + "\n" + e.what();

							SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Save failed", error.c_str(), window->GetSDLWindow());
						}
					}
				}
				catch (std::exception& e) {
					log.Error(std::string("Save failed: ") + e.what());
				}
			}

			bool selectMode = editor.tool == Tool::Select || editor.tool == Tool::Move;
			bool dragging = input.IsMousePressed(SDL_BUTTON_LEFT) || input.IsMousePressed(SDL_BUTTON_RIGHT);

			if (!dragging && Has(Command::Undo)) {
				doc.Undo(editor.selectedLayer);
				editor.selection.Clear();
			}

			if (!dragging && Has(Command::Redo)) {
				doc.Redo(editor.selectedLayer);
				editor.selection.Clear();	
			}

			if (!dragging) {
				if (Has(Command::ToolSelect)) editor.tool = Tool::Select;
				if (Has(Command::ToolMove)) editor.tool = Tool::Move;

				std::optional<Tool> paint;

				if (Has(Command::ToolDraw)) paint = Tool::Draw;
				if (Has(Command::ToolErase)) paint = Tool::Erase;
				if (Has(Command::ToolRect)) paint = Tool::Rect;
				if (Has(Command::ToolRectFill)) paint = Tool::RectFill;

				if (paint) {
					if (!IsPaintTool(editor.tool)) {
						editor.selection.Clear();
					}
					editor.tool = *paint;
				}
			}

			if (Has(Command::ReloadCatalog) && hasDocument) {
				std::optional<AssetRef> ref;
				const auto& assets = doc.catalog.data.assets;

				if (editor.selectedAsset >= 0 && editor.selectedAsset < (int)assets.size()) {
					ref = AssetRef{ assets[editor.selectedAsset].guid, assets[editor.selectedAsset].localId };
				}

				log.Info("Reloading Catalog...");
				Uint64 s = SDL_GetTicksNS();

				auto error = doc.ReloadCatalog();

				if (!error) {
					editor.selectedAsset = ref ? doc.catalog.IndexOf(*ref) : -1;

					Uint64 e = SDL_GetTicksNS();
					std::string es = GetElapsedTime(s, e);
					log.Info("Catalog reloaded" + es);
				}
				else {
					log.Error(error.value());
				}
			}

			if (!dragging && editor.selectedLayer >= 0 && ((Has(Command::Delete) && layerPanel.focused) || layerPanel.deleteRequested)) {
				doc.BeginEdit();
				doc.RemoveLayer(editor.selectedLayer);
				doc.EndEdit();

				editor.selectedLayer = -1;
				editor.selectedAsset = -1;
				prevLayer = -1;
				editor.selection.Clear();
			}

			if (!dragging && selectMode) {
				if (Has(Command::Delete) && !editor.selection.IsEmpty()) {
					doc.BeginEdit();
					for (auto& [layer, idx] : editor.selection.items) {
						doc.EraseMany(layer, idx);
					}
					doc.EndEdit();
					editor.selection.Clear();
				}
				if (Has(Command::SelectAll)) {
					std::map<int, std::vector<int>> m;
				
					for (int n : LayerPicking::SearchLayers(doc, editor)) {
						const Layer& l = doc.map.layers[n];
						if (!l.visible || l.cells.empty()) continue;

						for (int i = 0; i < (int)l.cells.size(); ++i) {
							m[n].push_back(i);
						}
					}

					editor.selection.Replace(std::move(m));

					ImGui::SetWindowFocus(nullptr);
				}
				if (Has(Command::ClearSelection)) editor.selection.Clear();

				glm::ivec2 nudge{ 0 };
				if (Has(Command::Up)) nudge.y += 1;
				if (Has(Command::Down)) nudge.y -= 1;
				if (Has(Command::Right)) nudge.x += 1;
				if (Has(Command::Left)) nudge.x -= 1;

				if (nudge != glm::ivec2{ 0 }) {
					doc.BeginEdit();
					for (auto& [layer, idx] : editor.selection.items) {
						doc.Move(layer, idx, nudge);
					}
					doc.EndEdit();
				}
			}

			if (Has(Command::ToggleThumbnails)) {
				editor.showThumbnails = !editor.showThumbnails;
			}

			if (Has(Command::MapSettings) && hasDocument) {
				mapSettingsDialog.Open(doc.source, doc.map.pivotMode == PivotMode::Bounds ? doc.BoundsPivotCell() : std::nullopt);
			}

			if (auto p = mapSettingsDialog.Applied()) {
				doc.ApplyGridParam(*p);
			}

			std::string newtitle = "GuidGridEditor";

			if (!doc.path.empty()) {
				newtitle = (doc.dirty ? "*" : "") + Utf8::FromPath(doc.path.filename()) + " - GuidGridEditor";
			}

			if (title != newtitle) {
				title = newtitle;

				SDL_SetWindowTitle(window->GetSDLWindow(), title.c_str());
			}

			if (doc.catalogVersion != currentCatalogVerision) {
				texture->Clear();
				currentCatalogVerision = doc.catalogVersion;
			}

#pragma endregion Update

#pragma region Render

			navigatorPanel.Render(doc, *cell, *texture, editor.showThumbnails);

			glViewport(0, 0, width, height);
			glClearColor(0.15f, 0.15f, 0.15f, 1.f);
			glClear(GL_COLOR_BUFFER_BIT);

			GridSetting shownGrid = newDialog.IsOpen() ? newDialog.Preview() : 
									mapSettingsDialog.IsOpen() ? mapSettingsDialog.Preview() : 
									doc.map.grid;

			if (editor.showGrid || newDialog.IsOpen() || mapSettingsDialog.IsOpen()) {
				grid->Draw(width, height, camera, shownGrid);
			}

			CellOverlay overlay;
			overlay.selection = &editor.selection;
			overlay.marquee = selectTool.Marquee();
			if (!overlay.marquee) overlay.marquee = placeTool.Area();
			overlay.preview = placeTool.Preview(input, camera, width, height, imgui->WantMouse(), doc, editor);
			overlay.move = movingTool.MovingCell(doc);
			overlay.eraseHover = placeTool.EraseHover(input, camera, width, height, imgui->WantMouse(), doc, editor);

			cell->Draw(width, height, editor.selectedLayer, camera, doc.map, shownGrid, doc.catalog, overlay, *texture, editor.showThumbnails, editor.showOutlines);

			imgui->BeginFrame();

			commands.reset();
			keymap.Poll(commands);

			menuBar.Draw(keymap, hasDocument, doc.CanUndo(), doc.CanRedo(), editor.showThumbnails, editor.showGrid, editor.showOutlines, windows, commands);
			
			toolPanel.Draw(keymap, editor, commands);
			infoBar.Draw(width, height, camera, input, imgui->WantMouse(), doc.map.grid, selectTool.Marquee(), selectTool.PendingCount(), placeTool.RectSize());

			ImGuiID id = ImGui::GetID("MainDockSpace");

			if (ImGui::DockBuilderGetNode(id) == nullptr || menuBar.requestResetLayout) {
				BuildDefaultLayout(id);

				layerPanel.open = true;
				palettePanel.open = true;
				warningPanel.open = true;

				menuBar.requestResetLayout = false;
			}

			ImGui::DockSpaceOverViewport(id, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
			
			infoPanel.Draw(width, height, camera, input, doc.map.grid);

			if (auto m = layerPanel.Draw(doc.map, editor, doc.catalog)) {
				doc.BeginEdit();
				doc.MoveLayer(m->from, m->to);
				doc.EndEdit();

				editor.selectedLayer = MovedIndex(editor.selectedLayer, m->from, m->to);
				prevLayer = editor.selectedLayer;

				std::map<int, std::vector<int>> moved;

				for (auto& [layer, idx] : editor.selection.items) {
					moved[MovedIndex(layer, m->from, m->to)] = std::move(idx);
				}
				editor.selection.Replace(std::move(moved));
			}

			palettePanel.Draw(doc.catalog, doc.map, editor, *texture);
			warningPanel.Draw(doc, camera, editor);
			navigatorPanel.Draw(camera, width, height);
			newDialog.Draw();
			mapSettingsDialog.Draw();
			consolePanel.Draw(log);

			imgui->DrawRender();


#pragma endregion Render

			window->Present();

			Uint64 elapsed = SDL_GetTicksNS() - framestart;
			if (elapsed < frame) SDL_DelayPrecise(frame - elapsed);
		}

#pragma endregion Running

	}
	catch (const std::exception& e) {
		std::string error = e.what() + std::string("\n\nGGE will close");
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "GGE - Fatal error", error.c_str(), nullptr);
		return 1;
	}

	return 0;
}