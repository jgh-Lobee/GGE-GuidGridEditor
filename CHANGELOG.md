# Change Log

## [0.3.1] - 2026-12-26

### Fixed
- Fixed an issue where new maps were always saved in Bounds mode, even when Grid Origin was selected.

### Source only
- Added a `linux` CMake preset for building from source on Linux.

[0.3.1]: https://github.com/jgh-Lobee/GGE-GuidGridEditor/releases/tag/v0.3.1



## [0.3.0] - 2026-12-20

### Added
- Added pivot mode (Bounds / Grid Origin) and Origin Cell.
- Added Keep Position in Map Settings.
- Added Navigator panel.
- Added Help menu with links to the GitHub page.

### Changed
- Maps are now saved in file format 2.

> With this update, GGE Package has also been updated to 0.2.0, so the file format changed from 1 to 2. Format 1 maps still open, and are saved as format 2. GGE 0.2.1 or earlier cannot open format 2 maps.


[0.3.0]: https://github.com/jgh-Lobee/GGE-GuidGridEditor/releases/tag/v0.3.0

## [0.2.1] - 2026-12-13

### Fixed
- Fixed an issue where it causes extreme frame rate drop when you drag hundreds of cells in Moving Tool.

[0.2.1]: https://github.com/jgh-Lobee/GGE-GuidGridEditor/releases/tag/v0.2.1

## [0.2.0] - 2026-12-11

### Added
- Added Erase tool, Rectangle, and Filled Rectangle tools.
- Added info on bottom bar that shows the cell position under the mouse, selection size and count, and rectangle size.
- Added View menu toggles for Grid and Layer outlines.

### Changed
- Preview and move ghosts use the same transparency.
- The cell under the mouse becomes semi-transparent in Erase tool.

[0.2.0]: https://github.com/jgh-Lobee/GGE-GuidGridEditor/releases/tag/v0.2.0

## [0.1.0] - 2026-12-05 - First Released

### Added
- Grid editor for Unity 2d map using a catalog from Unity.
- Draw / erase, select, move tools with undo / redo.
- Palette with thumbnails and search
- Layer per asset with drag and drop ordering
- Map settings (Cell Size, Cell Gap, Pivot)
- Warnings for missing assets, overlaps, duplicated layer ids.

[0.1.0]: https://github.com/jgh-Lobee/GGE-GuidGridEditor/releases/tag/v0.1.0