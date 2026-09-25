# FTerMan
How to install:
- Use make && sudo make install
# Default keybinds
fterman will prompt you on which keybind preset you want to use. Afterwards you will be able to customize them in the settings (Ctrl-O).  
Using non-ASCII symbols is currently unsupported and is underfined behaviour.
# Features
- Fast sorting with 4 options available (by size, last modified/accessed time and alphabetically)
- A search function
- 4 workspaces
- A function to save your current directory so you can open it on another workspace
- Built-in settings menu with:
- - Customizable keybinds (all default keybinds except for workspace keys)
- - Useful options (show/hide file size, use dynamic/static search, etc.)
- - Customizable colors for all types of entries
- Symlink destinations are shown next to the symlinks
- Dangling symlinks have their own color
- An option to open a path passed as argument
# Notes
- Modifying the config manually is generally not recommended. However is you wish to do so, you can see src/rawtui.c for non-standard keycodes.
- The color pairs are stored as foreground-background pairs of 3-bit values. See ANSI escape sequences for details on which value corresponds to which color.
# Copyright
FTerMan, RawTUI (modified) and xmltools are licensed under GNU General Public License version 3. See LICENSE for details.
