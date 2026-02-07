# Revolt Control Center for Linux

Control center for PcCom Revolt gaming laptops on Linux. This is a C++ reverse-engineered alternative to the Windows Control Center application.

## Supported Hardware

Based on the original Windows application analysis, this tool supports laptops with the following model codes:
- PH4AQxx, PH4ARxx, PH4AUxf, PH4AUxx, PH4AXxx
- PH4TQx1, PH4TRX1, PH4TUX1
- PH6AQxx, PH6ARxx, PH6TRX1

These are typically Clevo/Tongfang-based gaming laptops sold by PcCom/PCComponentes.

## Features

- **Performance Modes**: Gaming, Office, Turbo, Silent, Balance, 20dB modes
- **Fan Control**: Custom fan curves for CPU and GPU with hysteresis
- **Power Management**: CPU Power Limits (PL1/PL2), TCC Offset
- **Keyboard RGB**: 4-zone RGB keyboard control with effects
- **Per-Key RGB**: Individual key color control (on supported keyboards)
- **Light Bar Control**: LED light bar effects
- **Battery Protection**: Health modes for battery longevity
- **dGPU Control**: Discrete GPU power management
- **Modern GUI**: GTK4-based graphical interface with visual keyboard editor
- **CLI Tool**: Full-featured command-line interface

## Requirements

- Linux kernel 4.15+ with EC access support
- CMake 3.16+
- GCC 10+ or Clang 12+ (C++20 support)
- Root/sudo access (for EC communication)

### Build Dependencies

```bash
# Debian/Ubuntu
sudo apt install build-essential cmake pkg-config \
    libgtk-4-dev libgtkmm-4.0-dev \
    nlohmann-json3-dev

# Fedora
sudo dnf install gcc-c++ cmake pkgconfig \
    gtk4-devel gtkmm4.0-devel \
    nlohmann-json-devel

# Arch
sudo pacman -S base-devel cmake pkgconf \
    gtk4 gtkmm-4.0 \
    nlohmann-json
```

## Building

```bash
# Clone/download the project
cd revolt-control-linux

# Create build directory
mkdir build && cd build

# Configure
cmake ..

# Build CLI only (no GUI dependencies)
cmake -DBUILD_GUI=OFF ..

# Build
make -j$(nproc)

# Install (optional)
sudo make install
```

## Installation

### Quick Install

```bash
sudo ./scripts/install_service.sh
```

### Manual Setup

1. **Load required kernel modules:**

```bash
# Load EC access module with write support
sudo modprobe ec_sys write_support=1

# For persistent loading
echo "ec_sys" | sudo tee /etc/modules-load.d/revolt-control.conf
echo "options ec_sys write_support=1" | sudo tee /etc/modprobe.d/revolt-control.conf
```

2. **Run hardware detection:**

```bash
sudo ./scripts/detect_hardware.sh
```

3. **Run the application:**

```bash
sudo ./build/revolt-control status
```

## Usage

### Graphical Interface (GUI)

Launch the GUI application:

```bash
# Using pkexec (recommended - shows password dialog)
revolt-control-gui

# Or with sudo
sudo revolt-control-gui
```

The GUI includes:
- **Fans Tab**: Real-time temperature/fan gauges, manual control sliders, profile selector
- **Performance Tab**: Mode selection buttons, power limit controls (PL1/PL2/TCC), battery protection, dGPU toggle
- **Keyboard RGB Tab**: 
  - Zone color pickers
  - Effect selector with speed control
  - **Visual per-key editor** - click on keys to select and change their color
  - Quick presets (Gaming, Rainbow, WASD highlight, etc.)
  - Load/save custom per-key configurations
  - Lightbar control

![GUI Screenshot](docs/screenshot.png)

### Command Line Interface

```bash
# Show current status
sudo revolt-control status

# Set performance mode
sudo revolt-control mode gaming
sudo revolt-control mode office
sudo revolt-control mode turbo
sudo revolt-control mode silent
sudo revolt-control mode balance

# Set fan speed (0-100%)
sudo revolt-control fan cpu 50
sudo revolt-control fan gpu 60
sudo revolt-control fan auto

# Fan boost
sudo revolt-control fan boost on
sudo revolt-control fan boost off

# Fan profiles
sudo revolt-control profile list
sudo revolt-control profile apply M1T1

# Keyboard zone control
sudo revolt-control keyboard on
sudo revolt-control keyboard off
sudo revolt-control keyboard color FF0000
sudo revolt-control keyboard brightness 80
sudo revolt-control keyboard effect rainbow
sudo revolt-control keyboard zone 0 FF0000  # Set zone 0 to red

# Per-key RGB control
sudo revolt-control key list              # Show all key names
sudo revolt-control key W FF0000          # Set W key to red
sudo revolt-control key wasd FF0000       # Set WASD keys to red
sudo revolt-control key arrows 00FF00     # Set arrow keys to green
sudo revolt-control key numpad 0000FF     # Set numpad to blue
sudo revolt-control key frow FFFF00       # Set F1-F12 to yellow
sudo revolt-control key row 0 FF0000      # Set function row to red
sudo revolt-control key all 333333        # Set all keys to dim gray
sudo revolt-control key preset gaming     # Apply gaming preset
sudo revolt-control key preset rainbow    # Apply rainbow preset
sudo revolt-control key load myconfig.txt # Load custom config
sudo revolt-control key save myconfig.txt # Save current config

# Light bar
sudo revolt-control lightbar on
sudo revolt-control lightbar color 00FF00

# Battery protection
sudo revolt-control battery mode full
sudo revolt-control battery mode balanced
sudo revolt-control battery mode stationary

# dGPU control
sudo revolt-control dgpu on
sudo revolt-control dgpu off

# Continuous monitoring
sudo revolt-control monitor
```

### Systemd Service

```bash
# Enable auto-start
sudo systemctl enable revolt-control

# Start/stop service
sudo systemctl start revolt-control
sudo systemctl stop revolt-control

# Check status
sudo systemctl status revolt-control
```

## Project Structure

```
revolt-control-linux/
├── CMakeLists.txt           # Build configuration
├── include/
│   └── revolt/
│       ├── types.hpp        # Type definitions
│       ├── ec_controller.hpp # EC interface
│       ├── fan_control.hpp   # Fan control
│       ├── keyboard_rgb.hpp  # RGB keyboard + per-key
│       └── config_manager.hpp # Configuration
├── src/
│   ├── main_cli.cpp         # CLI application
│   ├── main_gui.cpp         # GUI application (optional)
│   ├── core/
│   │   ├── ec_controller.cpp
│   │   ├── fan_control.cpp
│   │   └── config_manager.cpp
│   ├── drivers/
│   │   └── hidraw_keyboard.cpp
│   └── gui/                  # GTK4 GUI (optional)
├── profiles/                 # Fan + per-key profiles
│   ├── M1T1.json            # Fan profile
│   ├── perkey-gaming.txt    # Per-key gaming config
│   └── perkey-rainbow.txt   # Per-key rainbow config
├── scripts/
│   ├── install_service.sh
│   └── detect_hardware.sh
└── tests/                    # Unit tests
```

## EC Register Map

Based on reverse engineering of the Windows application:

| Register | Function | Values |
|----------|----------|--------|
| 0x07 | CPU Temperature | 0-100°C |
| 0x08 | GPU Temperature | 0-100°C |
| 0x10 | CPU Fan Duty | 0-100% |
| 0x11 | GPU Fan Duty | 0-100% |
| 0x12-13 | CPU Fan RPM | 16-bit LE |
| 0x14-15 | GPU Fan RPM | 16-bit LE |
| 0x20 | Performance Mode | 0-6 |
| 0x30-31 | PL1 | Watts (16-bit) |
| 0x32-33 | PL2 | Watts (16-bit) |

*Note: Register addresses may vary by model and firmware version.*

## Fan Curve Format

Fan curves use the same JSON format as the Windows application:

```json
{
  "Activated": true,
  "Name": "Gaming",
  "CPU": [
    {"ID": 0, "UpT": 0, "DownT": 45, "Duty": 0},
    {"ID": 1, "UpT": 54, "DownT": 50, "Duty": 25},
    {"ID": 2, "UpT": 60, "DownT": 55, "Duty": 35},
    ...
  ],
  "GPU": [...]
}
```

- `UpT`: Temperature threshold to increase fan speed
- `DownT`: Temperature threshold to decrease fan speed (hysteresis)
- `Duty`: Fan duty cycle percentage (0-100)

## Per-Key RGB Format

Per-key configurations use a simple text format:

```
# Per-key RGB configuration
# Format: KEY_NAME=RRGGBB

# WASD keys - red
W=FF0000
A=FF0000
S=FF0000
D=FF0000

# Arrow keys - green
UP=00FF00
DOWN=00FF00
LEFT=00FF00
RIGHT=00FF00

# Space - blue
SPACE=0000FF
```

Available key names (use `revolt-control key list` for full list):
- **Letters**: A-Z
- **Numbers**: 0-9
- **Function**: ESC, F1-F12
- **Modifiers**: LSHIFT, RSHIFT, LCTRL, RCTRL, LALT, RALT, LMETA (Win)
- **Navigation**: INSERT, HOME, PAGEUP, DELETE, END, PAGEDOWN
- **Arrows**: UP, DOWN, LEFT, RIGHT
- **Numpad**: NUMLOCK, KP_0-KP_9, KP_PLUS, KP_MINUS, etc.
- **Special**: TAB, CAPS, SPACE, ENTER, BACKSPACE

### Built-in Presets

- **gaming**: Highlights WASD, arrows, number keys (1-5), and modifiers
- **rainbow**: Each row has a different color (red→orange→yellow→green→cyan→blue)

## Troubleshooting

### EC Access Denied

```bash
# Make sure ec_sys module is loaded with write support
sudo modprobe ec_sys write_support=1

# Check if EC is accessible
ls -la /sys/kernel/debug/ec/ec0/io
```

### No Compatible Hardware Found

```bash
# Run hardware detection
sudo ./scripts/detect_hardware.sh

# Check DMI info
sudo dmidecode -t system
```

### Keyboard RGB Not Working

```bash
# Check for HID devices
ls -la /dev/hidraw*

# Check permissions
sudo chmod 666 /dev/hidraw*

# Or add udev rules
sudo cp scripts/99-revolt-control.rules /etc/udev/rules.d/
sudo udevadm control --reload-rules
```

## Contributing

Contributions are welcome! Areas that need work:

1. **Hardware Testing**: Verify EC registers on different models
2. **RGB Keyboard**: Document HID protocol for different keyboard variants
3. **GUI**: Complete GTK4 interface implementation
4. **WMI Support**: Alternative EC access via ACPI/WMI

## Safety Warning

This software directly accesses hardware registers. Incorrect values could potentially:
- Cause system instability
- Damage hardware (extreme fan/power settings)
- Void warranty

Use at your own risk. Always test on your specific hardware model.

## License

GPL-3.0 - See LICENSE file

## Credits

- Reverse-engineered from PcCom Revolt Control Center 5.48.47.0
- Inspired by: clevo-indicator, tuxedo-control-center, nbfc-linux
- Fan profiles extracted from original Windows application
