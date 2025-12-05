# Auto-Sizing Text Source for OBS Studio

## Introduction

Auto-Sizing Text Source is an OBS Studio plugin that provides a text source with intelligent automatic font sizing. Unlike the standard GDI+ text plugin, this plugin can automatically adjust font size and add line breaks to fit text within a user-defined box size, ensuring optimal text display regardless of content length.

## Features

### Standard Text Features
* Full compatibility with standard GDI+ text plugin functionality
* Font selection, size, color, and opacity controls
* Text styling: Bold, Italic, Underline, Strikethrough
* Text alignment: Left, Center, Right (horizontal) and Top, Center, Bottom (vertical)
* Outline support with customizable size, color, and opacity
* Antialiasing for smooth text rendering
* Chat log mode support

### Auto-Sizing Feature (NEW!)
* **Intelligent Font Sizing**: Automatically calculates the optimal font size to fill a specified text box
* **Text Box Dimensions**: Set custom width and height for your text area
* **Font Size Limits**: Configure minimum and maximum font size constraints
* **Automatic Word Wrapping**: Text automatically wraps to fit within the specified width
* **Smart Scaling**: 
  - Short text (e.g., "Hi!") → Font size increases to fill the space
  - Long text → Font size decreases and line breaks are added to fit properly

## Platform Support

| Platform | Status | Notes |
|----------|--------|-------|
| Windows  | ✅ Full Support | Complete GDI+ rendering with all features |
| macOS    | ⚠️ Limited | Compiles but text rendering not yet implemented |
| Linux    | ⚠️ Limited | Compiles but text rendering not yet implemented |

**Note**: Full text rendering is currently only available on Windows. macOS and Linux builds will compile successfully but won't display text until platform-specific rendering is implemented.

## Installation

### Pre-built Binaries

Download the latest release from the [Releases](https://github.com/yourusername/obs-auto-text/releases) page and extract the plugin to your OBS Studio plugins directory:

**Windows:**
```
%ProgramFiles%\obs-studio\obs-plugins\64bit\
```

**macOS:**
```
~/Library/Application Support/obs-studio/plugins/
```

**Linux:**
```
~/.config/obs-studio/plugins/
```

### Building from Source

#### Prerequisites

| Platform  | Requirements |
|-----------|-------------|
| Windows   | Visual Studio 2022, CMake 3.30.5, Windows 10 SDK 10.0.20348.0+ |
| macOS     | Xcode 16.0, CMake 3.30.5 |
| Linux     | CMake 3.28.3, ninja-build, pkg-config, build-essential |

#### Build Instructions

1. Clone the repository:
```bash
git clone https://github.com/yourusername/obs-auto-text.git
cd obs-auto-text
```

2. Configure and build using CMake:
```bash
cmake --preset <platform-preset>
cmake --build build_<platform>
```

For detailed build instructions, see the [OBS Plugin Template Wiki](https://github.com/obsproject/obs-plugintemplate/wiki).

## Usage

1. In OBS Studio, add a new source and select **"Auto-Sizing Text"**
2. Enter your text in the text field
3. Configure standard text properties (font, color, alignment, etc.)
4. **Enable Auto-Sizing**:
   - Check "Enable Auto-Sizing"
   - Set your desired "Text Box Width" and "Text Box Height"
   - Set "Minimum Font Size" and "Maximum Font Size" limits
5. The plugin will automatically adjust the font size and wrap text to fit your specified dimensions

### Example Use Cases

* **Dynamic Chat Overlays**: Automatically scale chat messages to fit a consistent box size
* **Title Cards**: Ensure titles always fill a specific area regardless of length
* **Notification Banners**: Keep notifications uniform in size while accommodating varying message lengths
* **Stream Graphics**: Create consistent text elements that adapt to content

## How It Works

The plugin uses a binary search algorithm to find the optimal font size:
1. Tests font sizes between your minimum and maximum limits
2. Wraps text to fit the specified width at each test size
3. Measures the resulting text dimensions
4. Selects the largest font size that fits within your text box dimensions
5. Renders the text with optimal sizing and automatic line breaks

## GitHub Actions & CI

This repository includes automated builds via GitHub Actions:

* **Push**: Automatically builds on commits to `master` or `main` branches
* **Pull Requests**: Builds and validates code on PRs
* **Releases**: Creates release packages when semantic version tags are pushed

Build artifacts are automatically uploaded and can be downloaded from the Actions tab or Releases page.

### Building a Release

To create a release, push a semantic version tag (e.g., `1.0.0`, `1.2.3-beta1`) to the `main`/`master` branch. GitHub Actions will automatically:
- Build the plugin for all supported platforms
- Create a draft release
- Attach build artifacts to the release

## Development

### Project Structure

```
src/
├── plugin-main.c          # Plugin entry point and registration
├── text-source.h/cpp      # Main text source implementation
├── auto-size.h/cpp         # Auto-sizing algorithm
└── plugin-support.h/c.in  # Plugin utilities
```

### Contributing

Contributions are welcome! Please feel free to submit a Pull Request.

## License

This project is licensed under the GNU General Public License v2.0 - see the [LICENSE](LICENSE) file for details.

## Acknowledgments

* Built using the [OBS Plugin Template](https://github.com/obsproject/obs-plugintemplate)
* Based on the standard OBS Studio GDI+ text source functionality
