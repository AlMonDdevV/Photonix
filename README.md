# Photonix - Advanced OpenGL Drawing Editor

A lightweight, minimal Photoshop-like image editor built with OpenGL + GLFW for Linux. Prototype 1.

## Features

- **Drawing Tools**: Brush, Eraser, Rectangle, Circle, Line, Fill Bucket
- **Color Palette**: 8 built-in colors + custom color swatch display
- **Undo/Redo**: Up to 50 steps of history
- **Modern UI**: Visual toolbar with tool selection, color picker, and brush size display
- **Hardware Accelerated**: Uses OpenGL for fast, smooth rendering

## System Requirements

- Linux (Ubuntu/Debian-based systems)
- OpenGL-capable graphics card
- GLFW and OpenGL development headers

## Installation

### Install Dependencies

```bash
sudo apt-get update
sudo apt-get install -y libglfw3-dev libgl1-mesa-dev g++ make
```

### Build

```bash
cd /home/quara/Documents/Photonix
make
```

### Run

```bash
./run.sh
```

## Controls

### Tools (Keyboard)
| Key | Tool |
|-----|------|
| **B** | Brush (freehand drawing) |
| **E** | Eraser |
| **R** | Rectangle (click & drag to draw) |
| **C** | Circle (click & drag to draw) |
| **L** | Line (click & drag to draw) |
| **F** | Fill Bucket (click to fill area) |

### Colors (Mouse)
- **Click color swatches** in the toolbar to change color
- Available colors: Black, White, Red, Green, Blue, Yellow, Magenta, Cyan

### Brush Size (Keyboard)
| Key | Action |
|-----|--------|
| **+** or **=** | Increase brush size (1-50 pixels) |
| **-** | Decrease brush size |

### Edit Operations (Keyboard)
| Key | Action |
|-----|--------|
| **Z** | Undo (up to 50 steps) |
| **Y** | Redo |
| **Space** | Clear entire canvas |

### General (Keyboard)
| Key | Action |
|-----|--------|
| **Q** or **ESC** | Quit application |

## Usage Tips

1. **Drawing Area**: The white canvas below the toolbar is where you draw
2. **Toolbar**: At the top showing current tool (green), current color, and available colors
3. **Shapes**: For Rectangle, Circle, and Line tools, click and drag to draw
4. **Fill**: Click inside an area of uniform color to fill it

## File Structure

```
Photonix/
├── app.c++              # Main application source code
├── Makefile             # Build configuration
├── run.sh               # Launch script
└── README.md            # This file
```

## Building from Source

```bash
make clean              # Clean build artifacts
make                    # Build the application
make re                 # Clean and rebuild
```

## Technical Details

- **Language**: C++17
- **Graphics Library**: OpenGL + GLFW
- **Resolution**: 1024x768
- **Rendering**: Hardware-accelerated texture rendering
- **History**: Up to 50 undo states

## Known Limitations

- Text tool not yet implemented
- Image importing not yet implemented
- Single layer only
- No file save/load functionality (Prototype 1)

## Future Enhancements

- [ ] File save/load (PNG, JPG support)
- [ ] Text tool with font support
- [ ] Image importing
- [ ] Multiple layers
- [ ] Color picker from canvas
- [ ] Brush presets
- [ ] Anti-aliased rendering
- [ ] Touch input support

## Troubleshooting

### "No plugins found, falling back on no decorations"
This is normal on headless/minimal desktop environments. The app will still run fine.

### Window doesn't appear
Ensure you have a display server running (X11 or Wayland).

### Segmentation fault on startup
Try running with:
```bash
LIBDECOR_PLUGIN_DIR="" ./photonix
```

## Development

### IDE Setup
The project includes `.vscode/c_cpp_properties.json` for VS Code intellisense configuration.

### Compilation Flags
- `-std=c++17` - Modern C++ standard
- `-Wall` - Enable all warnings
- `-O2` - Optimization level 2
- `-lglfw -lGL` - Link GLFW and OpenGL libraries

## License

Prototype 1 - Educational Project

## Author

Photonix Team - 2026

---

**Status**: Prototype 1 (Core features working, ready for GitHub)
