# GGE (GuidGridEditor)

[English](README.md) | [한국어](README_ko.md)

## Overview

![0](docs/img/main_2.png)

GGE is a standalone editor for painting Unity 2D grid maps outside of Unity.

Export a catalog of your project's sprites and prefabs from Unity, then paint the map cell by cell in GGE.

When Unity imports the file, it finds the same assets and builds prefabs laid out exactly as you drew them.

**GGE references assets by their Unity GUID, not by path.** Renaming or moving assets in Unity does not affect your maps.

## Requirements
- Windows 10 / 11 (x64)
- Linux (x64) (tested on Ubuntu 26.04)
- A graphics driver that supports OpenGL 3.3
- Unity 6000.3 or later + GridMap for GGE package 0.2.0

## Workflow
```
Unity  Tools/GridMap/Export Catalog          -> <Project>/GridMapCache/catalog.json(catalog of assets' GUID) + thumbs/

GGE    Edit the map using the catalog        -> Save Assets/.../*.gridmap(cells positions and assets' GUID)

Unity  import .gridmap                       -> *_Generated/*_Tiles.prefab, *_Objects.prefab
```

## Installation

- The [Unity package](https://github.com/jgh-Lobee/GGE_Package) must be installed separately in your Unity project.

### Windows

1. Download GGE-0.3.0-win64.zip from [Release](https://github.com/jgh-Lobee/GGE-GuidGridEditor/releases) and extract it.

2. Run GGE.exe.


### Linux
- Building from source is required.

- **Requirements**
    - C++20 compiler, CMake 3.25+, Ninja, Git, pkg-config
    - [vcpkg](https://github.com/microsoft/vcpkg) with `VCPKG_ROOT` set
    - Autotools (autoconf, autoconf-archive, automake, libtool), Python 3 with venv
    - Development packages: X11, Xext, Xft, Wayland, xkbcommon, EGL, IBus
    - Noto Sans CJK or Nanum Gothic font (to display Korean text)

- **Build (adjust to your environment as needed)**
    ```
    cmake --preset linux
    cmake --build --preset linux-release
    ./build/linux/Release/GGE
    ```

## Getting Started
1. Open the [Unity package](https://github.com/jgh-Lobee/GGE_Package) page and follow its installation guide to install the package.

2. In the Unity Editor menu bar, click Tools/GridMap/Export Catalog.

    The catalog is saved and later its folder opens automatically.

    ```
    Export Catalog records the GUID, name, and preview image of sprites and prefabs in your project.

    GGE identifies assets by this GUID, and `.gridmap` files store GUIDs.

    Individual sprites in a sprite sheet are identified by GUID and localId
    ```

    ![1](docs/img/1_export.png)

3. Run GGE, click File->New... and set up the grid
    - Cell Size : The size of each cell
    - Cell Gap : The space between cells
    - Pivot Mode : How the origin of the prefab in Unity is decided.
        - Bounds : Uses Pivot. This can move the origin when the area of painted cells changes. Use this when the size is final or when the pivot should be relative to the map area.
        - Grid Origin : Uses Origin Cell. The origin stays at the bottom-left corner of Origin Cell. Use this when the map is edited many times and the origin must not be changed.
    - Pivot(0 ~ 1) : (Bounds) Relative to the area of all painted cells (0, 0 is the bottom-left, and 0.5, 0.5 is the center)
    - Origin Cell : (Grid Origin) The cell whose bottom-left corner becomes the origin

    Details in [Map Settings](#map-settings-ctrlshiftm)

    ![3](docs/img/4_2_new_grid_2.png)

4. Pick an asset from Palette, paint the map, and save it **inside the Assets folder of your Unity project** (Ctrl+S).

5. In the Unity Editor, select the `.gridmap` file and click **Generate Prefabs**.
    A new folder is created next to the file, and the prefabs are generated in it.

    ![4](docs/img/8_generate.png)

6. Check the generated prefabs and place them in your scene.

    If Tools/GridMap/AutoGenerate is on, the prefabs are automatically regenerated when you save in GGE, and will show in Unity editor.

    ![5](docs/img/9_placeScene.png)


> If you add or change assets in Unity, run Export Catalog again and click File->Reload Catalog (F5) in GGE.

## Features
### Layout

Each window below can be shown or hidden from the Window menu.

![6](docs/img/3_panels_num_3.png)

> Info, Console, Navigator are off by default.

### 1. Tool
- M: Move tool
- B: Draw tool (right-click to Erase)
- E: Erase tool
- ◻: Rectangle Tool
- ■: Filled Rectangle Tool
- S: Select tool

Draw and erase

![7](docs/img/1_drawerase.gif)

Select and drag to move

![8](docs/img/3_selectmove.gif)

Rectangle Tool (or Shift+Drag, Ctrl+Shift+Drag in Draw or Erase mode)
- Right-drag or Erase tool erases instead. (gif below only shows drawing)
- Esc while dragging will cancel.

![9](docs/img/3_rect.gif)

### 2. Info
- Mouse position
- Window size
- Mouse world position
- Mouse cell position
- Whether the mouse is in a cell gap (when Cell Gap is greater than 0)
- Camera zoom
- Camera offset
- FPS

### 3. 4. Layer, Palette
- The Palette lists the catalog (the assets in your Unity project).

- You can search for assets.
    - Assets that contain floor or unknown
        - ![10](docs/img/search_flun.png)
    - Exclude Assets that contain u
        - ![11](docs/img/search_exu.png)

- When you place an asset from the Palette, a layer is created automatically. Each asset gets its own layer.

- To delete layer, select it and press Delete, or right-click it and choose Delete.

- Drag and drop layers to reorder them. Higher layers are drawn in front, and in Unity the order becomes the Sorting Order of tile layers.

    Dragging a layer to the top

    ![12](docs/img/layerdrag.gif)

### 5. Console

- Shows the history and errors of opening, saving, and loading the catalog.

### 6. Warning
- Shows problems that may occur when the map is sent to Unity.

    - **Map** : Pivot is outside 0 ~ 1 (for example in a file edited by hand).
        - Unity clamps it to 0 ~ 1. Fix it in Map Settings (Ctrl+Shift+M).
        - It's not shown in Grid Origin mode, since Pivot is not used.
    - **Load** : An asset not in the catalog, an asset that is not a Sprite, or a catalog that cannot be found.
        - For assets, export the catalog again in Unity and click File->Reload Catalog(F5)
        - If the catalog cannot be found, check that the map is inside the Assets folder of your Unity project, and Export Catalog has been run.

    - **Overlap** : Cells of layers of the same kind (tile with tile, object with object) are placed on the same cell position.
        - Click the item to move to that position.
        - Layers of different kinds on the same cells are not reported.

    - **Duplicate id** : Two layers of the same kind have the same name.
        - Unity merges that into one, so rename one unless this is intended.

### 7. Navigator
- Shows the whole painted area in this map.
- You can jump to the mouse clicked position, or drag to move the view.

    ![13](docs/img/7_navigate.gif)

### Others

#### Map Settings (Ctrl+Shift+M)

- Changes Cell Size, Cell Gap, Pivot Mode, Pivot and Origin Cell of the current map.

- **Keep Position** : Shown when a Bounds map is switched to Grid Origin. Sets Origin Cell so the map stays where it is in Unity.
    - If the old origin was not on a cell corner, it shows how far to move the placed prefab in Unity. (less than one cell)

    ![14](docs/img/e_keep_position.png)

    ![15](docs/img/e_keep_position_2.png)

    ![16](docs/img/e_keep_position_3.png)

#### Help
- You can check the version of GGE and open GGE release page and Unity package page.

    ![17](docs/img/8_help.png)

## Controls
### Mouse
| Input | Action |
|---|---|
|Wheel| Zoom in / out (at the cursor) |
|Middle-drag| Pan |
|Left-drag (Draw)| Draw |
|Left-drag (Rectangle)| Draw a rectangle |
|Right-drag (Draw)| Erase |
|Right-drag (Rectangle)| Erase in a rectangle range |
|Shift+Drag / Ctrl+Shift+Drag (Draw, Erase)| Rectangle / Filled rectangle |
|Left-drag (Select / Move)| Box select, drag to move |

### Keyboard
| Input | Action |
|---|---|
|Ctrl+N / Ctrl+O| New map / Open |
|Ctrl+S / Ctrl+Shift+S| Save / Save As |
|Ctrl+Z| Undo |
|Ctrl+Shift+Z / Ctrl+Y| Redo |
|Ctrl+Shift+M| Map Settings (Cell Size, Cell Gap, Pivot Mode, Pivot, Origin Cell) |
|Ctrl+T| Toggle Thumbnails |
|F5| Reload catalog |
|B / S / M / E / R / Shift+R| Draw / Select / Move / Erase  / Rectangle / Filled rectangle|
|Esc (while dragging a rectangle)| Cancel|
|Ctrl+A / Esc| Select all / Clear selection |
|Delete| Delete selected cells |
|Delete (Layer selected on layer window focused)| Delete selected layer |
|Arrow keys| Move selected cells by one cell|

## Notes
- The GUID is stored in each asset's `.meta` files. If an asset is copied without its `.meta` or deleted and recreated, its GUID changes and the map can no longer find it (check [6.Warning](#6-warning) section)
- Each layer uses only one asset.
- Textures that are not Sprites are shown in gray in the Palette and cannot be placed.
- The catalog does not update automatically. Export it again in Unity and reload it in GGE.
- In Bounds mode, the prefab origin can change when the area of painted cells changes. Use Grid Origin to keep it fixed. [Details in Getting Started 3.](#getting-started)
- Grid Origin needs the Unity package 0.2.0 or later. Older packages always use Bounds.
- Maps saved in GGE 0.3.0 cannot be opened in GGE 0.2.1 or earlier.
- Version 0.3.0 provides a Windows executable only and has been tested only on Windows 10 / 11.

## Caution
- **The images in GridMapCache/thumbs are previews made by Unity. They are not the original files, but they show what your assets look like. GridMapCache can be regenerated at any time, so we recommend excluding it when sharing your project, for example by adding /GridMapCache/ to your .gitignore.**

- **Generate Prefabs button overwrites the content of the `*_Generated` folder. Child objects of each layer are recreated, overrides on placed objects are lost, and layers removed from the `*.gridmap` are deleted from the prefab. This also happens when AutoGenerate(Tools/GridMap/AutoGenerate, off by default) is turned on and the `*.gridmap` is reimported. Thus we recommend to keep a backup before generating.**

## License
GGE is distributed under the MIT License. See [LICENSE](LICENSE).

For third party licenses, see [THIRD_PARTY_NOTICES](THIRD_PARTY_NOTICES.md).

Unity is a trademark or registered trademark of Unity Technologies or its affiliates
in the U.S. and elsewhere. GGE is not affiliated with, sponsored by, or endorsed by Unity Technologies.