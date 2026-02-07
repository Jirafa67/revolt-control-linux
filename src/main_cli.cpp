/**
 * Revolt Control Center for Linux - CLI Application
 * 
 * Command-line interface for controlling PcCom Revolt laptop hardware
 */

#include "revolt/ec_controller.hpp"
#include "revolt/fan_control.hpp"
#include "revolt/keyboard_rgb.hpp"
#include "revolt/config_manager.hpp"

#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <cstring>

using namespace revolt;

void printUsage(const char* progName) {
    std::cout << "Revolt Control Center for Linux\n";
    std::cout << "Usage: " << progName << " <command> [options]\n\n";
    std::cout << "Commands:\n";
    std::cout << "  status              Show current system status\n";
    std::cout << "  mode <mode>         Set performance mode\n";
    std::cout << "                      Modes: office, gaming, turbo, silent, balance\n";
    std::cout << "  fan cpu|gpu <duty>  Set fan speed (0-100%)\n";
    std::cout << "  fan auto            Enable automatic fan control\n";
    std::cout << "  fan boost on|off    Enable/disable fan boost\n";
    std::cout << "  profile list        List available fan profiles\n";
    std::cout << "  profile apply <n>   Apply fan profile by name\n";
    std::cout << "\n--- Keyboard Zone Control ---\n";
    std::cout << "  keyboard on|off     Enable/disable keyboard backlight\n";
    std::cout << "  keyboard color <h>  Set keyboard color (hex: FF0000)\n";
    std::cout << "  keyboard brightness <0-100>\n";
    std::cout << "  keyboard effect <e> Set effect (static,breathing,wave,rainbow)\n";
    std::cout << "  keyboard zone <n> <hex>  Set zone N color (0-3)\n";
    std::cout << "\n--- Per-Key RGB Control ---\n";
    std::cout << "  key <name> <hex>    Set individual key color\n";
    std::cout << "                      Example: key W FF0000\n";
    std::cout << "  key list            Show all key names\n";
    std::cout << "  key preset <name>   Apply preset (gaming, rainbow)\n";
    std::cout << "  key load <file>     Load per-key config from file\n";
    std::cout << "  key save <file>     Save current per-key config\n";
    std::cout << "  key wasd <hex>      Set WASD keys color\n";
    std::cout << "  key arrows <hex>    Set arrow keys color\n";
    std::cout << "  key numpad <hex>    Set numpad keys color\n";
    std::cout << "  key frow <hex>      Set function row color (F1-F12)\n";
    std::cout << "  key row <n> <hex>   Set row N color (0-5)\n";
    std::cout << "  key all <hex>       Set all keys to same color\n";
    std::cout << "  key apply           Apply buffered per-key changes\n";
    std::cout << "\n--- Other ---\n";
    std::cout << "  lightbar on|off     Enable/disable light bar\n";
    std::cout << "  lightbar color <h>  Set light bar color (hex)\n";
    std::cout << "  battery mode <m>    Set battery protection mode\n";
    std::cout << "                      Modes: full, balanced, stationary\n";
    std::cout << "  dgpu on|off         Enable/disable discrete GPU\n";
    std::cout << "  monitor             Continuous monitoring mode\n";
    std::cout << "  help                Show this help message\n";
}

void printKeyList() {
    std::cout << "Available key names:\n\n";
    
    std::cout << "Function row:\n  ";
    std::cout << "ESC F1 F2 F3 F4 F5 F6 F7 F8 F9 F10 F11 F12 PRTSC SCROLL PAUSE\n\n";
    
    std::cout << "Number row:\n  ";
    std::cout << "GRAVE(`) 1 2 3 4 5 6 7 8 9 0 MINUS(-) EQUAL(=) BACKSPACE\n\n";
    
    std::cout << "Top letter row:\n  ";
    std::cout << "TAB Q W E R T Y U I O P LBRACKET([) RBRACKET(]) BACKSLASH(\\)\n\n";
    
    std::cout << "Home row:\n  ";
    std::cout << "CAPS A S D F G H J K L SEMICOLON(;) APOSTROPHE(') ENTER\n\n";
    
    std::cout << "Bottom row:\n  ";
    std::cout << "LSHIFT Z X C V B N M COMMA(,) DOT(.) SLASH(/) RSHIFT\n\n";
    
    std::cout << "Control row:\n  ";
    std::cout << "LCTRL LMETA(WIN) LALT SPACE RALT FN MENU RCTRL\n\n";
    
    std::cout << "Arrow keys:\n  ";
    std::cout << "UP DOWN LEFT RIGHT\n\n";
    
    std::cout << "Navigation:\n  ";
    std::cout << "INSERT HOME PAGEUP DELETE END PAGEDOWN\n\n";
    
    std::cout << "Numpad:\n  ";
    std::cout << "NUMLOCK KP_SLASH KP_ASTERISK KP_MINUS\n  ";
    std::cout << "KP_7 KP_8 KP_9 KP_PLUS\n  ";
    std::cout << "KP_4 KP_5 KP_6\n  ";
    std::cout << "KP_1 KP_2 KP_3 KP_ENTER\n  ";
    std::cout << "KP_0 KP_DOT\n\n";
    
    std::cout << "Special:\n  ";
    std::cout << "LOGO\n";
}

void printStatus(ECController& ec) {
    auto status = ec.getSystemStatus();
    
    std::cout << "\n=== System Status ===\n\n";
    
    // Performance mode
    std::cout << "Performance Mode: ";
    switch (status.current_mode) {
        case PerformanceMode::Office: std::cout << "Office"; break;
        case PerformanceMode::Gaming: std::cout << "Gaming"; break;
        case PerformanceMode::Turbo: std::cout << "Turbo"; break;
        case PerformanceMode::Silent: std::cout << "Silent"; break;
        case PerformanceMode::Balance: std::cout << "Balance"; break;
        case PerformanceMode::Mode20dB: std::cout << "20dB"; break;
        case PerformanceMode::Custom: std::cout << "Custom"; break;
    }
    std::cout << "\n\n";
    
    // Temperatures
    std::cout << "Temperatures:\n";
    std::cout << "  CPU: " << status.temps.cpu_temp << "°C\n";
    std::cout << "  GPU: " << status.temps.gpu_temp << "°C\n";
    std::cout << "\n";
    
    // Fans
    std::cout << "Fan Speeds:\n";
    std::cout << "  CPU: " << status.fans.cpu_rpm << " RPM (" 
              << status.fans.cpu_duty << "%)\n";
    std::cout << "  GPU: " << status.fans.gpu_rpm << " RPM (" 
              << status.fans.gpu_duty << "%)\n";
    std::cout << "\n";
    
    // Power
    std::cout << "Power Limits:\n";
    std::cout << "  PL1: " << status.power.pl1 << "W\n";
    std::cout << "  PL2: " << status.power.pl2 << "W\n";
    std::cout << "  TCC Offset: " << (int)status.power.tcc_offset << "\n";
    std::cout << "\n";
    
    // Battery
    std::cout << "Battery:\n";
    std::cout << "  Level: " << status.battery.percentage << "%\n";
    std::cout << "  Status: " << (status.battery.charging ? "Charging" : 
                                  (status.battery.ac_connected ? "Plugged in" : "On battery"))
              << "\n";
    std::cout << "  Health: " << status.battery.health_percent << "%\n";
    std::cout << "  Protection: ";
    switch (status.battery.protection_mode) {
        case BatteryStatus::ProtectionMode::HighCapacity: std::cout << "Full"; break;
        case BatteryStatus::ProtectionMode::Balanced: std::cout << "Balanced"; break;
        case BatteryStatus::ProtectionMode::Stationary: std::cout << "Stationary"; break;
    }
    std::cout << "\n\n";
    
    // dGPU
    std::cout << "Discrete GPU: " << (status.dgpu_active ? "Active" : "Sleeping") << "\n";
}

void monitorMode(ECController& ec) {
    std::cout << "Entering monitoring mode. Press Ctrl+C to exit.\n\n";
    
    while (true) {
        auto temps = ec.getTemperatures();
        auto fans = ec.getFanSpeeds();
        
        // Clear line and print
        std::cout << "\rCPU: " << std::setw(3) << temps.cpu_temp << "°C "
                  << std::setw(5) << fans.cpu_rpm << "RPM | "
                  << "GPU: " << std::setw(3) << temps.gpu_temp << "°C "
                  << std::setw(5) << fans.gpu_rpm << "RPM"
                  << std::flush;
        
        usleep(1000000); // 1 second
    }
}

PerformanceMode parseMode(const std::string& mode) {
    if (mode == "office") return PerformanceMode::Office;
    if (mode == "gaming") return PerformanceMode::Gaming;
    if (mode == "turbo") return PerformanceMode::Turbo;
    if (mode == "silent") return PerformanceMode::Silent;
    if (mode == "balance") return PerformanceMode::Balance;
    if (mode == "20db") return PerformanceMode::Mode20dB;
    return PerformanceMode::Office;
}

RGBColor parseHexColor(const std::string& hex) {
    uint32_t value = std::stoul(hex, nullptr, 16);
    return RGBColor::fromHex(value);
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        printUsage(argv[0]);
        return 1;
    }
    
    std::string command = argv[1];
    
    if (command == "help" || command == "-h" || command == "--help") {
        printUsage(argv[0]);
        return 0;
    }
    
    // Check for root
    if (getuid() != 0) {
        std::cerr << "Error: This program requires root privileges.\n";
        std::cerr << "Run with: sudo " << argv[0] << " " << command << "\n";
        return 1;
    }
    
    // Initialize EC controller
    ECController ec;
    auto result = ec.initialize();
    
    if (!result.ok()) {
        std::cerr << "Error: " << result.message << "\n";
        std::cerr << "Make sure the required kernel modules are loaded:\n";
        std::cerr << "  sudo modprobe ec_sys write_support=1\n";
        return 1;
    }
    
    // Initialize config manager
    ConfigManager config;
    config.initialize();
    
    // Process commands
    if (command == "status") {
        printStatus(ec);
    }
    else if (command == "mode") {
        if (argc < 3) {
            std::cerr << "Error: Mode required\n";
            return 1;
        }
        auto mode = parseMode(argv[2]);
        result = ec.setPerformanceMode(mode);
        if (result.ok()) {
            std::cout << "Performance mode set to: " << argv[2] << "\n";
        } else {
            std::cerr << "Error: " << result.message << "\n";
            return 1;
        }
    }
    else if (command == "fan") {
        if (argc < 3) {
            std::cerr << "Error: Fan command required\n";
            return 1;
        }
        
        std::string subCmd = argv[2];
        
        if (subCmd == "auto") {
            // Enable automatic fan control
            FanProfileManager profiles(ec);
            profiles.loadProfiles(config.getPaths().profilesDir);
            profiles.disableManualControl();
            std::cout << "Automatic fan control enabled\n";
        }
        else if (subCmd == "boost") {
            if (argc < 4) {
                std::cerr << "Error: on/off required\n";
                return 1;
            }
            bool enable = (strcmp(argv[3], "on") == 0);
            result = ec.enableFanBoost(enable);
            if (result.ok()) {
                std::cout << "Fan boost " << (enable ? "enabled" : "disabled") << "\n";
            } else {
                std::cerr << "Error: " << result.message << "\n";
                return 1;
            }
        }
        else if (subCmd == "cpu" || subCmd == "gpu") {
            if (argc < 4) {
                std::cerr << "Error: Duty percentage required\n";
                return 1;
            }
            int duty = std::stoi(argv[3]);
            FanType fan = (subCmd == "cpu") ? FanType::CPU : FanType::GPU;
            result = ec.setFanDuty(fan, duty);
            if (result.ok()) {
                std::cout << subCmd << " fan set to " << duty << "%\n";
            } else {
                std::cerr << "Error: " << result.message << "\n";
                return 1;
            }
        }
    }
    else if (command == "profile") {
        if (argc < 3) {
            std::cerr << "Error: Profile command required\n";
            return 1;
        }
        
        FanProfileManager profiles(ec);
        profiles.loadProfiles(config.getPaths().profilesDir);
        
        std::string subCmd = argv[2];
        
        if (subCmd == "list") {
            std::cout << "Available profiles:\n";
            for (const auto& name : profiles.getProfileNames()) {
                std::cout << "  " << name << "\n";
            }
        }
        else if (subCmd == "apply") {
            if (argc < 4) {
                std::cerr << "Error: Profile name required\n";
                return 1;
            }
            result = profiles.applyProfile(argv[3]);
            if (result.ok()) {
                std::cout << "Applied profile: " << argv[3] << "\n";
            } else {
                std::cerr << "Error: " << result.message << "\n";
                return 1;
            }
        }
    }
    else if (command == "keyboard") {
        if (argc < 3) {
            std::cerr << "Error: Keyboard command required\n";
            return 1;
        }
        
        KeyboardController keyboard;
        result = keyboard.initialize();
        
        if (!result.ok()) {
            std::cerr << "Warning: " << result.message << "\n";
            std::cerr << "(Keyboard control may not work without proper hardware)\n";
        }
        
        std::string subCmd = argv[2];
        
        if (subCmd == "on") {
            result = keyboard.setEnabled(true);
            if (result.ok()) {
                std::cout << "Keyboard backlight enabled\n";
            }
        }
        else if (subCmd == "off") {
            result = keyboard.setEnabled(false);
            if (result.ok()) {
                std::cout << "Keyboard backlight disabled\n";
            }
        }
        else if (subCmd == "color") {
            if (argc < 4) {
                std::cerr << "Error: Hex color required (e.g., FF0000)\n";
                return 1;
            }
            RGBColor color = parseHexColor(argv[3]);
            result = keyboard.setColor(color);
            if (result.ok()) {
                std::cout << "Keyboard color set to #" << argv[3] << "\n";
            }
        }
        else if (subCmd == "brightness") {
            if (argc < 4) {
                std::cerr << "Error: Brightness (0-100) required\n";
                return 1;
            }
            int brightness = std::stoi(argv[3]);
            result = keyboard.setBrightness(brightness);
            if (result.ok()) {
                std::cout << "Brightness set to " << brightness << "%\n";
            }
        }
        else if (subCmd == "effect") {
            if (argc < 4) {
                std::cerr << "Error: Effect name required\n";
                return 1;
            }
            std::string effect = argv[3];
            KeyboardEffect eff = KeyboardEffect::Static;
            if (effect == "breathing") eff = KeyboardEffect::Breathing;
            else if (effect == "wave") eff = KeyboardEffect::Wave;
            else if (effect == "rainbow") eff = KeyboardEffect::Rainbow;
            else if (effect == "flash") eff = KeyboardEffect::Flash;
            else if (effect == "reactive") eff = KeyboardEffect::Reactive;
            
            result = keyboard.setEffect(eff);
            if (result.ok()) {
                std::cout << "Effect set to: " << effect << "\n";
            }
        }
        else if (subCmd == "zone") {
            if (argc < 5) {
                std::cerr << "Error: zone <index> <hex_color>\n";
                return 1;
            }
            int zone = std::stoi(argv[3]);
            RGBColor color = parseHexColor(argv[4]);
            result = keyboard.setZoneColor(zone, color);
            if (result.ok()) {
                std::cout << "Zone " << zone << " color set to #" << argv[4] << "\n";
            }
        }
        else {
            std::cerr << "Unknown keyboard command: " << subCmd << "\n";
            return 1;
        }
        
        if (!result.ok()) {
            std::cerr << "Error: " << result.message << "\n";
            return 1;
        }
    }
    else if (command == "key") {
        if (argc < 3) {
            std::cerr << "Error: Key command required\n";
            printKeyList();
            return 1;
        }
        
        KeyboardController keyboard;
        result = keyboard.initialize();
        
        if (!result.ok()) {
            std::cerr << "Error: " << result.message << "\n";
            return 1;
        }
        
        if (!keyboard.hasPerKeyRGB()) {
            std::cerr << "Error: Per-key RGB not supported on this hardware\n";
            return 1;
        }
        
        std::string subCmd = argv[2];
        
        if (subCmd == "list") {
            printKeyList();
        }
        else if (subCmd == "preset") {
            if (argc < 4) {
                std::cerr << "Error: Preset name required (gaming, rainbow)\n";
                return 1;
            }
            std::string preset = argv[3];
            if (preset == "gaming") {
                result = keyboard.applyPresetGaming();
            } else if (preset == "rainbow") {
                result = keyboard.applyPresetRainbow();
            } else {
                std::cerr << "Unknown preset: " << preset << "\n";
                return 1;
            }
            if (result.ok()) {
                std::cout << "Applied preset: " << preset << "\n";
            }
        }
        else if (subCmd == "load") {
            if (argc < 4) {
                std::cerr << "Error: File path required\n";
                return 1;
            }
            result = keyboard.applyPresetCustom(argv[3]);
            if (result.ok()) {
                std::cout << "Loaded per-key config from: " << argv[3] << "\n";
            }
        }
        else if (subCmd == "save") {
            if (argc < 4) {
                std::cerr << "Error: File path required\n";
                return 1;
            }
            if (keyboard.getKeyColorMap().saveToFile(argv[3])) {
                std::cout << "Saved per-key config to: " << argv[3] << "\n";
            } else {
                std::cerr << "Error: Failed to save file\n";
                return 1;
            }
        }
        else if (subCmd == "wasd") {
            if (argc < 4) {
                std::cerr << "Error: Hex color required\n";
                return 1;
            }
            RGBColor color = parseHexColor(argv[3]);
            keyboard.setKeyColor(KeyCode::KEY_W, color);
            keyboard.setKeyColor(KeyCode::KEY_A, color);
            keyboard.setKeyColor(KeyCode::KEY_S, color);
            keyboard.setKeyColor(KeyCode::KEY_D, color);
            result = keyboard.applyKeyColors();
            if (result.ok()) {
                std::cout << "WASD keys set to #" << argv[3] << "\n";
            }
        }
        else if (subCmd == "arrows") {
            if (argc < 4) {
                std::cerr << "Error: Hex color required\n";
                return 1;
            }
            RGBColor color = parseHexColor(argv[3]);
            keyboard.setKeyColor(KeyCode::KEY_UP, color);
            keyboard.setKeyColor(KeyCode::KEY_DOWN, color);
            keyboard.setKeyColor(KeyCode::KEY_LEFT, color);
            keyboard.setKeyColor(KeyCode::KEY_RIGHT, color);
            result = keyboard.applyKeyColors();
            if (result.ok()) {
                std::cout << "Arrow keys set to #" << argv[3] << "\n";
            }
        }
        else if (subCmd == "numpad") {
            if (argc < 4) {
                std::cerr << "Error: Hex color required\n";
                return 1;
            }
            RGBColor color = parseHexColor(argv[3]);
            KeyColorMap map = keyboard.getKeyColorMap();
            map.setNumpad(color);
            keyboard.setAllKeys(map);
            result = keyboard.applyKeyColors();
            if (result.ok()) {
                std::cout << "Numpad set to #" << argv[3] << "\n";
            }
        }
        else if (subCmd == "frow") {
            if (argc < 4) {
                std::cerr << "Error: Hex color required\n";
                return 1;
            }
            RGBColor color = parseHexColor(argv[3]);
            KeyColorMap map = keyboard.getKeyColorMap();
            map.setFunctionRow(color);
            keyboard.setAllKeys(map);
            result = keyboard.applyKeyColors();
            if (result.ok()) {
                std::cout << "Function row set to #" << argv[3] << "\n";
            }
        }
        else if (subCmd == "row") {
            if (argc < 5) {
                std::cerr << "Error: row <index> <hex_color>\n";
                return 1;
            }
            int row = std::stoi(argv[3]);
            if (row < 0 || row > 5) {
                std::cerr << "Error: Row must be 0-5\n";
                return 1;
            }
            RGBColor color = parseHexColor(argv[4]);
            KeyColorMap map = keyboard.getKeyColorMap();
            map.setRow(row, color);
            keyboard.setAllKeys(map);
            result = keyboard.applyKeyColors();
            if (result.ok()) {
                std::cout << "Row " << row << " set to #" << argv[4] << "\n";
            }
        }
        else if (subCmd == "all") {
            if (argc < 4) {
                std::cerr << "Error: Hex color required\n";
                return 1;
            }
            RGBColor color = parseHexColor(argv[3]);
            KeyColorMap map;
            map.setAllKeys(color);
            keyboard.setAllKeys(map);
            result = keyboard.applyKeyColors();
            if (result.ok()) {
                std::cout << "All keys set to #" << argv[3] << "\n";
            }
        }
        else if (subCmd == "apply") {
            result = keyboard.applyKeyColors();
            if (result.ok()) {
                std::cout << "Per-key colors applied\n";
            }
        }
        else {
            // Assume it's a key name with color
            if (argc < 4) {
                std::cerr << "Error: key <name> <hex_color>\n";
                printKeyList();
                return 1;
            }
            std::string keyName = argv[2];
            RGBColor color = parseHexColor(argv[3]);
            result = keyboard.setKeyColor(keyName, color);
            if (result.ok()) {
                result = keyboard.applyKeyColors();
            }
            if (result.ok()) {
                std::cout << "Key " << keyName << " set to #" << argv[3] << "\n";
            }
        }
        
        if (!result.ok()) {
            std::cerr << "Error: " << result.message << "\n";
            return 1;
        }
    }
    else if (command == "battery") {
        if (argc < 4 || strcmp(argv[2], "mode") != 0) {
            std::cerr << "Error: battery mode <full|balanced|stationary>\n";
            return 1;
        }
        
        BatteryStatus::ProtectionMode mode;
        std::string modeStr = argv[3];
        
        if (modeStr == "full") mode = BatteryStatus::ProtectionMode::HighCapacity;
        else if (modeStr == "balanced") mode = BatteryStatus::ProtectionMode::Balanced;
        else if (modeStr == "stationary") mode = BatteryStatus::ProtectionMode::Stationary;
        else {
            std::cerr << "Error: Unknown battery mode\n";
            return 1;
        }
        
        result = ec.setBatteryProtectionMode(mode);
        if (result.ok()) {
            std::cout << "Battery protection mode set to: " << modeStr << "\n";
        } else {
            std::cerr << "Error: " << result.message << "\n";
            return 1;
        }
    }
    else if (command == "dgpu") {
        if (argc < 3) {
            std::cerr << "Error: on/off required\n";
            return 1;
        }
        bool enable = (strcmp(argv[2], "on") == 0);
        result = ec.setDGPUEnabled(enable);
        if (result.ok()) {
            std::cout << "Discrete GPU " << (enable ? "enabled" : "disabled") << "\n";
        } else {
            std::cerr << "Error: " << result.message << "\n";
            return 1;
        }
    }
    else if (command == "monitor") {
        monitorMode(ec);
    }
    else {
        std::cerr << "Unknown command: " << command << "\n";
        printUsage(argv[0]);
        return 1;
    }
    
    ec.shutdown();
    return 0;
}
