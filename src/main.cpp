#include <SDL3/SDL_main.h>
#include <glad/glad.h>

#include <memory>
#include <iostream>

#include "Window/MainWindow.h"

#include "IO/NFDGuard.hpp"
#include "IO/FileDialog.hpp"
#include "IO/GridMapIO.hpp"

#include "Camera/Camera.hpp"

#include "Render/GridRenderer/GridRenderer.h"
#include "Render/CellRenderer/CellRenderer.hpp"
#include "Render/TextureCache.hpp"

#include "Input/input.hpp"
#include "Input/KeyMap.hpp"

#include "GUI/ImGuiLayer.h"
#include "GUI/InfoPanel.hpp"
#include "GUI/LayerPanel.hpp"
#include "GUI/MenuBar.hpp"
#include "GUI/PalettePanel.hpp"
#include "GUI/WarningPanel.hpp"
#include "GUI/NewMapDialog.hpp"
#include "GUI/ToolPanel.hpp"
#include "GUI/MapSettingsDialog.hpp"
#include "GUI/ConsolePanel.hpp"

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

bool ConfirmDiscardChanges(SDL_Window* window, Document& doc, const char* message) {
	if (!doc.dirty) return true;

	switch (ShowSavePrompt(window, message)) {
		case 0:
			try {
				doc.Save();
				return true;
			}
			catch (std::exception& e) {
				SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Save Failed", e.what(), window);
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

int main(int, char**) {
	try {
		Camera camera;

		InputManager input;

		InfoPanel infoPanel;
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

		std::cout << "Running...\n";

		bool hasDocument = false;

		bool running = true;

		int width, height;
		int currentCatalogVerision = -1;
		int prevLayer = -1;

		WindowToggle windows[] = {
			{ "Info", &infoPanel.open },
			{ "Layers", &layerPanel.open },
			{ "Palette", &palettePanel.open },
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

			if (Has(Command::New) && ConfirmDiscardChanges(window->GetSDLWindow(), doc, "before creating a new file?")) {
				newDialog.Open(doc.source);
			}

			if (auto pa = newDialog.Created()) {
				std::filesystem::path start = doc.path.empty() ? std::filesystem::path("NewGridMap.gridmap") : doc.path.parent_path() / "NewGridMap.gridmap";

				if (auto p = FileDialog::SaveGridMapDialog(window->GetSDLWindow(), start)) {
					log.Info("Creating " + p->filename().string() + "...");
					Uint64 s = SDL_GetTicksNS();

					try {
						GridMapIO::SaveGridmap(*p, GridMap{}, GridMapIO::NewSource(*pa));
						doc.OpenFile(*p);
						editor.selectedLayer = -1;
						editor.selectedAsset = -1;
						hasDocument = true;

						Uint64 e = SDL_GetTicksNS();
						std::string es = GetElapsedTime(s, e);
						log.Info("Create Complete" + es);
					}
					catch (std::exception& e) {
						log.Error(std::string("Create Failed ") + e.what());

						SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "New Failed", e.what(), window->GetSDLWindow());
					}
				}
			}

			if (Has(Command::Exit)) {
				quitRequest = true;
			}

			if (quitRequest && ConfirmDiscardChanges(window->GetSDLWindow(), doc, "before exiting?")) {
				running = false;
			}

			if (Has(Command::Open)) {
				pendingOpen = FileDialog::OpenGridMapDialog(window->GetSDLWindow());
			}

			if (pendingOpen && !ConfirmDiscardChanges(window->GetSDLWindow(), doc, "before opening another file?")) {
				pendingOpen.reset();
			}

			if (pendingOpen && pendingOpen->extension() != ".gridmap") {
				SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Open Failed", "not a .gridmap file", window->GetSDLWindow());
				pendingOpen.reset();
			}

			if (pendingOpen) {
				log.Info("Opening " + pendingOpen->filename().string() + "...");
				Uint64 s = SDL_GetTicksNS();

				try {
					doc.OpenFile(*pendingOpen);
					editor.selectedLayer = -1;
					editor.selectedAsset = -1;

					Uint64 e = SDL_GetTicksNS();
					std::string es = GetElapsedTime(s, e);
					log.Info("Open Complete" + es);
				}
				catch (const std::exception& e) {
					log.Error(std::string("Open Failed ") + e.what());
					SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Open Failed", e.what(), window->GetSDLWindow());
				}

				pendingOpen.reset();
				hasDocument = true;
			}

			if (Has(Command::Save) && !doc.path.empty()) {
				log.Info("Saving " + doc.path.filename().string() + "...");
				Uint64 s = SDL_GetTicksNS();
				 
				try {
					doc.Save();

					Uint64 e = SDL_GetTicksNS();
					std::string es = GetElapsedTime(s, e);
					log.Info("Save Completed" + es);
				}
				catch (std::exception& e) {
					log.Error(std::string("Save Failed ") + e.what());
					SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Save Failed", e.what(), window->GetSDLWindow());
				}
			}

			if (Has(Command::SaveAs) && !doc.path.empty()) {
				try {
					if (auto p = FileDialog::SaveGridMapDialog(window->GetSDLWindow(), doc.path)) {
						log.Info("Saving As " + p->filename().string() + "...");
						Uint64 s = SDL_GetTicksNS();

						doc.SaveAs(*p);

						Uint64 e = SDL_GetTicksNS();
						std::string es = GetElapsedTime(s, e);
						log.Info("Save Completed" + es);
					}
				}
				catch (std::exception& e) {
					log.Error(std::string("Save Failed ") + e.what());
					SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Save Failed", e.what(), window->GetSDLWindow());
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
				if (Has(Command::ToolDraw)) {
					if (editor.tool != Tool::Draw) {
						editor.selection.Clear();
					}
					editor.tool = Tool::Draw;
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
					log.Info("Catalog Reloaded" + es);
				}
				else {
					log.Error(error.value());
				}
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
				mapSettingsDialog.Open(doc.source);
			}

			if (auto p = mapSettingsDialog.Applied()) {
				doc.ApplyGridParam(*p);
			}

			std::string newtitle = "GuidGridEditor";

			if (!doc.path.empty()) {
				std::u8string name = doc.path.filename().u8string();
				newtitle = (doc.dirty ? "*" : "") + std::string(reinterpret_cast<const char*>(name.c_str())) + " - GuidGridEditor";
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

			glViewport(0, 0, width, height);
			glClearColor(0.15f, 0.15f, 0.15f, 1.f);
			glClear(GL_COLOR_BUFFER_BIT);

			GridSetting shownGrid = newDialog.IsOpen() ? newDialog.Preview() : 
									mapSettingsDialog.IsOpen() ? mapSettingsDialog.Preview() : 
									doc.map.grid;

			grid->Draw(width, height, camera, shownGrid);

			CellOverlay overlay;
			overlay.selection = &editor.selection;
			overlay.marquee = selectTool.Marquee();
			overlay.preview = placeTool.Preview(input, camera, width, height, imgui->WantMouse(), doc, editor);
			overlay.move = movingTool.MovingCell(doc);

			cell->Draw(width, height, editor.selectedLayer, camera, doc.map, shownGrid, doc.catalog, overlay, *texture, editor.showThumbnails);

			imgui->BeginFrame();

			commands.reset();
			keymap.Poll(commands);

			menuBar.Draw(keymap, hasDocument, doc.CanUndo(), doc.CanRedo(), editor.showThumbnails, windows, commands);
			
			toolPanel.Draw(keymap, editor, commands);
			ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);
			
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
		SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "GGE", e.what(), nullptr);
		return 1;
	}

	std::cout << "\nExit";

	return 0;
}