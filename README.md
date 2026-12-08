# sc4-terrain-extensions

A DLL Plugin for SimCity 4 that provides terrain extension tools. The plugin creates custom terrain manipulation tools accessible through buttons in the terrain menu and through in-game cheat codes.

## Features

### Terrain Menu Buttons

The plugin adds these buttons to the terrain menu:

- **Flatten**: Flattens terrain areas to a specified height
- **Constant Grade**: Creates paths with constant grade/slope between two points
- **Bridge Approach**: Creates bridge approaches, the same tool as `bridgebuilder`

### Command-Line Terrain Tools

Activated using the cheat code `earthbender` followed by tool commands:

- **Constant Grade Tool**: Creates paths with constant grade/slope between two points
- **Flatten Tool**: Flattens terrain areas to a specified height
- **Bridge Approach Tool**: Creates bridge approaches with specified parameters

### Drag-Based Tools

Activated using the cheat code `bridgebuilder` followed by tool name:

- **Bridge Approach Drag Tool**: Interactive bridge approach creation with real-time parameter adjustment using scroll wheel
- Parameter adjustment with modifier keys (Shift/Ctrl/Alt) for different settings
- Visual feedback during drag operations

### Terrain Overlays and Snapshots

- `contour`: Shows or hides a contour line overlay. Type `contour help` for the settings.
- `slope`: Shows or hides a slope heatmap. Type `slope help` for the settings.
- `terrainsnap`: Shows or hides the terrain snapshot panel. Use it to restore an earlier terrain state.

## System Requirements

* SimCity 4 version 641
* Windows 10 or later
* [SC4RenderServices](https://github.com/caspervg/sc4-render-services) v0.8.1 or later
* [Microsoft Visual C++ 2015-2022 Redistributable (x86)](https://aka.ms/vs/17/release/vc_redist.x86.exe)

The plugin may work on Windows 7 or later, but I do not have the ability to test that.

## Installation

1. Close SimCity 4.
2. Install SC4RenderServices first. `SC4RenderServices.dll` must be in your Plugins folder.
3. Run the `SC4TerrainExtensions-<version>-Setup.exe` installer from the release zip.
4. Select your SimCity 4 game folder and your Plugins folder.
   The installer checks the game version and the SC4RenderServices version.
   It copies `SC4TerrainExtensions.dll`, `SC4TerrainExtensions.dat` and `SC4TerrainExtensions.ini` into the Plugins folder.
5. Start SimCity 4.

### Update check

Once a day, the plugin asks GitHub if a newer release is available.
If there is one, the plugin tells you when the region view opens.
To turn this off, set `CheckForUpdates=false` in `SC4TerrainExtensions.ini`.

## Troubleshooting

The plugin should write a `SC4TerrainExtensions.log` file in `%USERPROFILE%\Documents\SimCity 4`.    
The log contains status information for the most recent run of the plugin.

# License

This project is licensed under the terms of the GNU Lesser General Public License version 3.0.    
See [LICENSE.txt](LICENSE.txt) for more information.

## 3rd party code

[gzcom-dll](https://github.com/nsgomez/gzcom-dll/tree/master) Located in the vendor folder, MIT License.    
[spdlog](https://github.com/gabime/spdlog) Located in the vendor folder, MIT License.    
[args](https://github.com/Taywee/args) Located in the vendor folder, MIT License.    
[mINI](https://github.com/metayeti/mINI) Located in the vendor folder, MIT License.    
[Windows Implementation Library](https://github.com/microsoft/wil) - MIT License    
[sc4-dll-basics](https://github.com/0xC0000054/sc4-dll-basics) Located in the vendor folder, MIT License.    

# Source Code

## Prerequisites

* Visual Studio 2022 or CLion with Visual Studio toolchain
* CMake 3.20+
* Windows 10 or later

## Building the plugin

```bash
# Configure with CMake presets
cmake --preset vs2022-win32-debug     # Debug build
cmake --preset vs2022-win32-release   # Release build

# Build
cmake --build cmake-build-debug-visual-studio --config Debug
cmake --build cmake-build-release-visual-studio --config Release
```

The build system automatically deploys the DLL to your SimCity 4 Plugins folder.

## Debugging the plugin

Configure your IDE to launch SimCity 4 with the following command line:    
`-intro:off -CPUcount:1 -w -CustomResolution:enabled -r1920x1080x32`

You may need to adjust the window resolution for your primary screen.
