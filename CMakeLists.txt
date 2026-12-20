cmake_minimum_required(VERSION 3.25)

project(GuidGridEditor
    VERSION 0.3.0
    DESCRIPTION "GGE: external grid editor for Unity 2D"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Libraries come from vcpkg (vcpkg.json, manifest mode)
find_package(SDL3 CONFIG REQUIRED)
find_package(imgui CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(nlohmann_json CONFIG REQUIRED)
find_package(Stb REQUIRED)
find_package(nfd CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)

add_executable(GGE
    
  "src/Window/MainWindow.cpp" "src/Window/MainWindow.hpp" "src/main.cpp" "src/Render/GridRenderer/GridRenderer.cpp" "src/Render/GridRenderer/GridRenderer.hpp" "src/Render/Shader/Shader.hpp" "src/Render/Shader/Shader.cpp" "src/Camera/Camera.hpp"  "src/Input/input.hpp" "src/Input/input.cpp" "src/GUI/ImGuiLayer.hpp" "src/GUI/ImGuiLayer.cpp" "src/GUI/InfoPanel.hpp" "src/Map/GridMap.hpp" "src/IO/GridMapIO.hpp" "src/IO/GridMapIO.cpp" "src/IO/FileDialog.hpp" "src/IO/FileDialog.cpp" "src/IO/NFDGuard.hpp" "src/GUI/MenuBar.hpp" "src/Map/Document.cpp" "src/GUI/LayerPanel.hpp" "src/Render/CellRenderer/CellRenderer.cpp" "src/Map/Catalog.cpp" "src/Map/Catalog.hpp" "src/IO/CatalogIO.cpp" "src/Map/LayerColor.hpp" "src/GUI/PalettePanel.hpp" "src/Editor/PlaceTool.hpp" "src/Editor/Bresenham.hpp" "src/GUI/WarningPanel.hpp" "src/Editor/PlacePreview.hpp" "src/GUI/NewMapDialog.hpp" "src/Render/TextureCache.cpp" "src/Render/TextureCache.hpp" "src/GUI/ToolPanel.hpp" "src/Input/KeyMap.hpp" "src/Editor/Selection.hpp" "src/Editor/SelectTool.hpp" "src/Editor/CellOverlay.hpp" "src/Editor/MovePreview.hpp" "src/Editor/MovingTool.hpp" "src/IO/GridParams.hpp" "src/IO/Utf8.hpp" "src/GUI/MapSettingsDialog.hpp" "src/Editor/LayerPicking.hpp" "src/Editor/Log.hpp" "src/GUI/ConsolePanel.hpp" "src/IO/FileIO.hpp" "src/Render/RenderFBO.hpp" "src/Render/RenderFBO.cpp" "src/GUI/NavigatorPanel.hpp")
   
target_compile_definitions(GGE PRIVATE JSON_DIAGNOSTICS=1 GGE_VERSION="${PROJECT_VERSION}")

file(GLOB GGE_SHADERS CONFIGURE_DEPENDS
    "${CMAKE_SOURCE_DIR}/src/Render/Shader/*.vert"
    "${CMAKE_SOURCE_DIR}/src/Render/Shader/*.frag") 

add_custom_target(GGE_Shaders
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:GGE>/Shader"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${GGE_SHADERS} "$<TARGET_FILE_DIR:GGE>/Shader" DEPENDS ${GGE_SHADERS})

add_dependencies(GGE GGE_Shaders)

target_include_directories(GGE PRIVATE
    src
    ${Stb_INCLUDE_DIR}
)

target_link_libraries(GGE PRIVATE
    SDL3::SDL3
    imgui::imgui
    glad::glad
    nlohmann_json::nlohmann_json
    nfd::nfd
    glm::glm
)

if (MSVC)
    # /utf-8: Korean string literals and UTF-8 sources
    target_compile_options(GGE PRIVATE /utf-8 /W4 /permissive-)
    # Window app (no console) in Release only, console kept in Debug for logs
    set_target_properties(GGE PROPERTIES
        WIN32_EXECUTABLE $<CONFIG:Release>
        VS_DEBUGGER_WORKING_DIRECTORY "$<TARGET_FILE_DIR:GGE>")
else()
    target_compile_options(GGE PRIVATE -Wall -Wextra)
endif()
