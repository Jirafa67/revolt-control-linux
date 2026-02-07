#include "revolt/keyboard_rgb.hpp"
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <cstring>
#include <fstream>
#include <sstream>
#include <cmath>
#include <linux/hidraw.h>
#include <sys/ioctl.h>

namespace revolt {

// ============================================================================
// Key name/code mapping
// ============================================================================

const char* getKeyName(KeyCode key) {
    static const char* names[] = {
        // Function row
        "ESC", "F1", "F2", "F3", "F4", "F5", "F6", "F7", "F8", "F9", "F10", "F11", "F12",
        "PRTSC", "SCROLL", "PAUSE",
        // Number row
        "GRAVE", "1", "2", "3", "4", "5", "6", "7", "8", "9", "0", "MINUS", "EQUAL", "BACKSPACE",
        "INSERT", "HOME", "PAGEUP", "NUMLOCK", "KP_SLASH", "KP_ASTERISK", "KP_MINUS",
        // QWERTY row
        "TAB", "Q", "W", "E", "R", "T", "Y", "U", "I", "O", "P", "LBRACKET", "RBRACKET", "BACKSLASH",
        "DELETE", "END", "PAGEDOWN", "KP_7", "KP_8", "KP_9", "KP_PLUS",
        // Home row
        "CAPS", "A", "S", "D", "F", "G", "H", "J", "K", "L", "SEMICOLON", "APOSTROPHE", "ENTER",
        "KP_4", "KP_5", "KP_6",
        // Bottom row
        "LSHIFT", "Z", "X", "C", "V", "B", "N", "M", "COMMA", "DOT", "SLASH", "RSHIFT",
        "UP", "KP_1", "KP_2", "KP_3", "KP_ENTER",
        // Control row
        "LCTRL", "LMETA", "LALT", "SPACE", "RALT", "FN", "MENU", "RCTRL",
        "LEFT", "DOWN", "RIGHT", "KP_0", "KP_DOT",
        // Special
        "LOGO"
    };
    
    uint8_t idx = static_cast<uint8_t>(key);
    if (idx < sizeof(names) / sizeof(names[0])) {
        return names[idx];
    }
    return "UNKNOWN";
}

KeyCode getKeyCode(const std::string& name) {
    // Map of name -> KeyCode
    static const std::map<std::string, KeyCode> keyMap = {
        {"ESC", KeyCode::KEY_ESC}, {"F1", KeyCode::KEY_F1}, {"F2", KeyCode::KEY_F2},
        {"F3", KeyCode::KEY_F3}, {"F4", KeyCode::KEY_F4}, {"F5", KeyCode::KEY_F5},
        {"F6", KeyCode::KEY_F6}, {"F7", KeyCode::KEY_F7}, {"F8", KeyCode::KEY_F8},
        {"F9", KeyCode::KEY_F9}, {"F10", KeyCode::KEY_F10}, {"F11", KeyCode::KEY_F11},
        {"F12", KeyCode::KEY_F12}, {"PRTSC", KeyCode::KEY_PRTSC}, {"SCROLL", KeyCode::KEY_SCROLL},
        {"PAUSE", KeyCode::KEY_PAUSE}, {"GRAVE", KeyCode::KEY_GRAVE}, {"`", KeyCode::KEY_GRAVE},
        {"1", KeyCode::KEY_1}, {"2", KeyCode::KEY_2}, {"3", KeyCode::KEY_3},
        {"4", KeyCode::KEY_4}, {"5", KeyCode::KEY_5}, {"6", KeyCode::KEY_6},
        {"7", KeyCode::KEY_7}, {"8", KeyCode::KEY_8}, {"9", KeyCode::KEY_9},
        {"0", KeyCode::KEY_0}, {"MINUS", KeyCode::KEY_MINUS}, {"-", KeyCode::KEY_MINUS},
        {"EQUAL", KeyCode::KEY_EQUAL}, {"=", KeyCode::KEY_EQUAL},
        {"BACKSPACE", KeyCode::KEY_BACKSPACE}, {"INSERT", KeyCode::KEY_INSERT},
        {"HOME", KeyCode::KEY_HOME}, {"PAGEUP", KeyCode::KEY_PAGEUP},
        {"TAB", KeyCode::KEY_TAB},
        {"Q", KeyCode::KEY_Q}, {"W", KeyCode::KEY_W}, {"E", KeyCode::KEY_E},
        {"R", KeyCode::KEY_R}, {"T", KeyCode::KEY_T}, {"Y", KeyCode::KEY_Y},
        {"U", KeyCode::KEY_U}, {"I", KeyCode::KEY_I}, {"O", KeyCode::KEY_O},
        {"P", KeyCode::KEY_P}, {"LBRACKET", KeyCode::KEY_LBRACKET}, {"[", KeyCode::KEY_LBRACKET},
        {"RBRACKET", KeyCode::KEY_RBRACKET}, {"]", KeyCode::KEY_RBRACKET},
        {"BACKSLASH", KeyCode::KEY_BACKSLASH}, {"\\", KeyCode::KEY_BACKSLASH},
        {"DELETE", KeyCode::KEY_DELETE}, {"END", KeyCode::KEY_END},
        {"PAGEDOWN", KeyCode::KEY_PAGEDOWN},
        {"CAPS", KeyCode::KEY_CAPS}, {"CAPSLOCK", KeyCode::KEY_CAPS},
        {"A", KeyCode::KEY_A}, {"S", KeyCode::KEY_S}, {"D", KeyCode::KEY_D},
        {"F", KeyCode::KEY_F}, {"G", KeyCode::KEY_G}, {"H", KeyCode::KEY_H},
        {"J", KeyCode::KEY_J}, {"K", KeyCode::KEY_K}, {"L", KeyCode::KEY_L},
        {"SEMICOLON", KeyCode::KEY_SEMICOLON}, {";", KeyCode::KEY_SEMICOLON},
        {"APOSTROPHE", KeyCode::KEY_APOSTROPHE}, {"'", KeyCode::KEY_APOSTROPHE},
        {"ENTER", KeyCode::KEY_ENTER}, {"RETURN", KeyCode::KEY_ENTER},
        {"LSHIFT", KeyCode::KEY_LSHIFT}, {"SHIFT", KeyCode::KEY_LSHIFT},
        {"Z", KeyCode::KEY_Z}, {"X", KeyCode::KEY_X}, {"C", KeyCode::KEY_C},
        {"V", KeyCode::KEY_V}, {"B", KeyCode::KEY_B}, {"N", KeyCode::KEY_N},
        {"M", KeyCode::KEY_M}, {"COMMA", KeyCode::KEY_COMMA}, {",", KeyCode::KEY_COMMA},
        {"DOT", KeyCode::KEY_DOT}, {".", KeyCode::KEY_DOT},
        {"SLASH", KeyCode::KEY_SLASH}, {"/", KeyCode::KEY_SLASH},
        {"RSHIFT", KeyCode::KEY_RSHIFT},
        {"UP", KeyCode::KEY_UP}, {"DOWN", KeyCode::KEY_DOWN},
        {"LEFT", KeyCode::KEY_LEFT}, {"RIGHT", KeyCode::KEY_RIGHT},
        {"LCTRL", KeyCode::KEY_LCTRL}, {"CTRL", KeyCode::KEY_LCTRL},
        {"LMETA", KeyCode::KEY_LMETA}, {"WIN", KeyCode::KEY_LMETA}, {"SUPER", KeyCode::KEY_LMETA},
        {"LALT", KeyCode::KEY_LALT}, {"ALT", KeyCode::KEY_LALT},
        {"SPACE", KeyCode::KEY_SPACE}, {" ", KeyCode::KEY_SPACE},
        {"RALT", KeyCode::KEY_RALT}, {"FN", KeyCode::KEY_FN},
        {"MENU", KeyCode::KEY_MENU}, {"RCTRL", KeyCode::KEY_RCTRL},
        {"LOGO", KeyCode::KEY_LOGO},
        // Numpad
        {"NUMLOCK", KeyCode::KEY_NUMLOCK},
        {"KP_0", KeyCode::KEY_KP_0}, {"KP0", KeyCode::KEY_KP_0},
        {"KP_1", KeyCode::KEY_KP_1}, {"KP1", KeyCode::KEY_KP_1},
        {"KP_2", KeyCode::KEY_KP_2}, {"KP2", KeyCode::KEY_KP_2},
        {"KP_3", KeyCode::KEY_KP_3}, {"KP3", KeyCode::KEY_KP_3},
        {"KP_4", KeyCode::KEY_KP_4}, {"KP4", KeyCode::KEY_KP_4},
        {"KP_5", KeyCode::KEY_KP_5}, {"KP5", KeyCode::KEY_KP_5},
        {"KP_6", KeyCode::KEY_KP_6}, {"KP6", KeyCode::KEY_KP_6},
        {"KP_7", KeyCode::KEY_KP_7}, {"KP7", KeyCode::KEY_KP_7},
        {"KP_8", KeyCode::KEY_KP_8}, {"KP8", KeyCode::KEY_KP_8},
        {"KP_9", KeyCode::KEY_KP_9}, {"KP9", KeyCode::KEY_KP_9},
    };
    
    // Convert to uppercase
    std::string upper = name;
    for (auto& c : upper) c = toupper(c);
    
    auto it = keyMap.find(upper);
    if (it != keyMap.end()) {
        return it->second;
    }
    
    return KeyCode::KEY_ESC;  // Default fallback
}

// ============================================================================
// KeyColorMap Implementation
// ============================================================================

// Key positions (row, col) for gradient calculations
const std::map<KeyCode, std::pair<uint8_t, uint8_t>> KeyColorMap::s_keyPositions = {
    // Row 0 - Function keys
    {KeyCode::KEY_ESC, {0, 0}}, {KeyCode::KEY_F1, {0, 2}}, {KeyCode::KEY_F2, {0, 3}},
    {KeyCode::KEY_F3, {0, 4}}, {KeyCode::KEY_F4, {0, 5}}, {KeyCode::KEY_F5, {0, 7}},
    {KeyCode::KEY_F6, {0, 8}}, {KeyCode::KEY_F7, {0, 9}}, {KeyCode::KEY_F8, {0, 10}},
    {KeyCode::KEY_F9, {0, 12}}, {KeyCode::KEY_F10, {0, 13}}, {KeyCode::KEY_F11, {0, 14}},
    {KeyCode::KEY_F12, {0, 15}},
    
    // Row 1 - Numbers
    {KeyCode::KEY_GRAVE, {1, 0}}, {KeyCode::KEY_1, {1, 1}}, {KeyCode::KEY_2, {1, 2}},
    {KeyCode::KEY_3, {1, 3}}, {KeyCode::KEY_4, {1, 4}}, {KeyCode::KEY_5, {1, 5}},
    {KeyCode::KEY_6, {1, 6}}, {KeyCode::KEY_7, {1, 7}}, {KeyCode::KEY_8, {1, 8}},
    {KeyCode::KEY_9, {1, 9}}, {KeyCode::KEY_0, {1, 10}}, {KeyCode::KEY_MINUS, {1, 11}},
    {KeyCode::KEY_EQUAL, {1, 12}}, {KeyCode::KEY_BACKSPACE, {1, 14}},
    
    // Row 2 - QWERTY
    {KeyCode::KEY_TAB, {2, 0}}, {KeyCode::KEY_Q, {2, 1}}, {KeyCode::KEY_W, {2, 2}},
    {KeyCode::KEY_E, {2, 3}}, {KeyCode::KEY_R, {2, 4}}, {KeyCode::KEY_T, {2, 5}},
    {KeyCode::KEY_Y, {2, 6}}, {KeyCode::KEY_U, {2, 7}}, {KeyCode::KEY_I, {2, 8}},
    {KeyCode::KEY_O, {2, 9}}, {KeyCode::KEY_P, {2, 10}}, {KeyCode::KEY_LBRACKET, {2, 11}},
    {KeyCode::KEY_RBRACKET, {2, 12}}, {KeyCode::KEY_BACKSLASH, {2, 13}},
    
    // Row 3 - Home row
    {KeyCode::KEY_CAPS, {3, 0}}, {KeyCode::KEY_A, {3, 1}}, {KeyCode::KEY_S, {3, 2}},
    {KeyCode::KEY_D, {3, 3}}, {KeyCode::KEY_F, {3, 4}}, {KeyCode::KEY_G, {3, 5}},
    {KeyCode::KEY_H, {3, 6}}, {KeyCode::KEY_J, {3, 7}}, {KeyCode::KEY_K, {3, 8}},
    {KeyCode::KEY_L, {3, 9}}, {KeyCode::KEY_SEMICOLON, {3, 10}}, {KeyCode::KEY_APOSTROPHE, {3, 11}},
    {KeyCode::KEY_ENTER, {3, 13}},
    
    // Row 4 - Bottom
    {KeyCode::KEY_LSHIFT, {4, 0}}, {KeyCode::KEY_Z, {4, 2}}, {KeyCode::KEY_X, {4, 3}},
    {KeyCode::KEY_C, {4, 4}}, {KeyCode::KEY_V, {4, 5}}, {KeyCode::KEY_B, {4, 6}},
    {KeyCode::KEY_N, {4, 7}}, {KeyCode::KEY_M, {4, 8}}, {KeyCode::KEY_COMMA, {4, 9}},
    {KeyCode::KEY_DOT, {4, 10}}, {KeyCode::KEY_SLASH, {4, 11}}, {KeyCode::KEY_RSHIFT, {4, 13}},
    
    // Row 5 - Control
    {KeyCode::KEY_LCTRL, {5, 0}}, {KeyCode::KEY_LMETA, {5, 1}}, {KeyCode::KEY_LALT, {5, 2}},
    {KeyCode::KEY_SPACE, {5, 6}}, {KeyCode::KEY_RALT, {5, 10}}, {KeyCode::KEY_FN, {5, 11}},
    {KeyCode::KEY_MENU, {5, 12}}, {KeyCode::KEY_RCTRL, {5, 13}},
    
    // Arrow keys
    {KeyCode::KEY_UP, {4, 15}}, {KeyCode::KEY_LEFT, {5, 14}},
    {KeyCode::KEY_DOWN, {5, 15}}, {KeyCode::KEY_RIGHT, {5, 16}},
};

KeyColorMap::KeyColorMap() {
    // Initialize all keys to off
    for (auto& color : m_colors) {
        color = RGBColor(0, 0, 0);
    }
}

void KeyColorMap::setKeyColor(KeyCode key, const RGBColor& color) {
    size_t idx = static_cast<size_t>(key);
    if (idx < m_colors.size()) {
        m_colors[idx] = color;
    }
}

RGBColor KeyColorMap::getKeyColor(KeyCode key) const {
    size_t idx = static_cast<size_t>(key);
    if (idx < m_colors.size()) {
        return m_colors[idx];
    }
    return RGBColor(0, 0, 0);
}

void KeyColorMap::setAllKeys(const RGBColor& color) {
    for (auto& c : m_colors) {
        c = color;
    }
}

void KeyColorMap::setRow(uint8_t row, const RGBColor& color) {
    for (const auto& [key, pos] : s_keyPositions) {
        if (pos.first == row) {
            setKeyColor(key, color);
        }
    }
}

void KeyColorMap::setColumn(uint8_t col, const RGBColor& color) {
    for (const auto& [key, pos] : s_keyPositions) {
        if (pos.second == col) {
            setKeyColor(key, color);
        }
    }
}

void KeyColorMap::setWASD(const RGBColor& color) {
    setKeyColor(KeyCode::KEY_W, color);
    setKeyColor(KeyCode::KEY_A, color);
    setKeyColor(KeyCode::KEY_S, color);
    setKeyColor(KeyCode::KEY_D, color);
}

void KeyColorMap::setArrows(const RGBColor& color) {
    setKeyColor(KeyCode::KEY_UP, color);
    setKeyColor(KeyCode::KEY_DOWN, color);
    setKeyColor(KeyCode::KEY_LEFT, color);
    setKeyColor(KeyCode::KEY_RIGHT, color);
}

void KeyColorMap::setFunctionRow(const RGBColor& color) {
    setKeyColor(KeyCode::KEY_ESC, color);
    for (int i = 0; i < 12; i++) {
        setKeyColor(static_cast<KeyCode>(static_cast<uint8_t>(KeyCode::KEY_F1) + i), color);
    }
}

void KeyColorMap::setNumpad(const RGBColor& color) {
    setKeyColor(KeyCode::KEY_NUMLOCK, color);
    setKeyColor(KeyCode::KEY_KP_SLASH, color);
    setKeyColor(KeyCode::KEY_KP_ASTERISK, color);
    setKeyColor(KeyCode::KEY_KP_MINUS, color);
    setKeyColor(KeyCode::KEY_KP_PLUS, color);
    setKeyColor(KeyCode::KEY_KP_ENTER, color);
    for (int i = 0; i <= 9; i++) {
        // KP_0 to KP_9
        setKeyColor(static_cast<KeyCode>(static_cast<uint8_t>(KeyCode::KEY_KP_0) + i), color);
    }
}

const std::array<RGBColor, static_cast<size_t>(KeyCode::KEY_MAX)>& KeyColorMap::getData() const {
    return m_colors;
}

void KeyColorMap::applyGradientHorizontal(const RGBColor& left, const RGBColor& right) {
    for (const auto& [key, pos] : s_keyPositions) {
        float t = pos.second / 16.0f;  // Normalize to 0-1
        RGBColor color(
            left.r + (right.r - left.r) * t,
            left.g + (right.g - left.g) * t,
            left.b + (right.b - left.b) * t
        );
        setKeyColor(key, color);
    }
}

void KeyColorMap::applyGradientVertical(const RGBColor& top, const RGBColor& bottom) {
    for (const auto& [key, pos] : s_keyPositions) {
        float t = pos.first / 5.0f;  // 6 rows, normalize to 0-1
        RGBColor color(
            top.r + (bottom.r - top.r) * t,
            top.g + (bottom.g - top.g) * t,
            top.b + (bottom.b - top.b) * t
        );
        setKeyColor(key, color);
    }
}

void KeyColorMap::applyRainbow() {
    for (const auto& [key, pos] : s_keyPositions) {
        // Rainbow based on column position
        float hue = (pos.second / 17.0f) * 360.0f;
        
        // HSV to RGB (simplified, S=1, V=1)
        int hi = static_cast<int>(hue / 60.0f) % 6;
        float f = hue / 60.0f - hi;
        float q = 1.0f - f;
        float t = f;
        
        RGBColor color;
        switch (hi) {
            case 0: color = RGBColor(255, t * 255, 0); break;
            case 1: color = RGBColor(q * 255, 255, 0); break;
            case 2: color = RGBColor(0, 255, t * 255); break;
            case 3: color = RGBColor(0, q * 255, 255); break;
            case 4: color = RGBColor(t * 255, 0, 255); break;
            default: color = RGBColor(255, 0, q * 255); break;
        }
        setKeyColor(key, color);
    }
}

void KeyColorMap::applyGamingHighlight() {
    // Base color for all keys
    setAllKeys(RGBColor(30, 30, 50));
    
    // Highlight WASD in bright color
    setWASD(RGBColor(255, 50, 50));
    
    // Arrow keys
    setArrows(RGBColor(50, 255, 50));
    
    // Space bar
    setKeyColor(KeyCode::KEY_SPACE, RGBColor(100, 100, 255));
    
    // Shift, Ctrl for gaming
    setKeyColor(KeyCode::KEY_LSHIFT, RGBColor(255, 150, 0));
    setKeyColor(KeyCode::KEY_LCTRL, RGBColor(255, 150, 0));
    
    // ESC
    setKeyColor(KeyCode::KEY_ESC, RGBColor(255, 0, 0));
    
    // Number keys
    for (int i = 1; i <= 5; i++) {
        setKeyColor(static_cast<KeyCode>(static_cast<uint8_t>(KeyCode::KEY_1) + i - 1),
                    RGBColor(0, 200, 255));
    }
}

bool KeyColorMap::loadFromFile(const std::string& path) {
    std::ifstream file(path);
    if (!file) return false;
    
    std::string line;
    while (std::getline(file, line)) {
        // Format: KEY_NAME=RRGGBB
        auto eqPos = line.find('=');
        if (eqPos == std::string::npos) continue;
        
        std::string keyName = line.substr(0, eqPos);
        std::string colorHex = line.substr(eqPos + 1);
        
        // Trim whitespace
        keyName.erase(0, keyName.find_first_not_of(" \t"));
        keyName.erase(keyName.find_last_not_of(" \t") + 1);
        colorHex.erase(0, colorHex.find_first_not_of(" \t#"));
        colorHex.erase(colorHex.find_last_not_of(" \t\n\r") + 1);
        
        KeyCode key = getKeyCode(keyName);
        uint32_t hex = std::stoul(colorHex, nullptr, 16);
        setKeyColor(key, RGBColor::fromHex(hex));
    }
    
    return true;
}

bool KeyColorMap::saveToFile(const std::string& path) const {
    std::ofstream file(path);
    if (!file) return false;
    
    file << "# Per-key RGB configuration\n";
    file << "# Format: KEY_NAME=RRGGBB\n\n";
    
    for (size_t i = 0; i < m_colors.size(); i++) {
        KeyCode key = static_cast<KeyCode>(i);
        const RGBColor& color = m_colors[i];
        
        // Only save non-black keys
        if (color.r > 0 || color.g > 0 || color.b > 0) {
            char hexBuf[8];
            snprintf(hexBuf, sizeof(hexBuf), "%02X%02X%02X", color.r, color.g, color.b);
            file << getKeyName(key) << "=" << hexBuf << "\n";
        }
    }
    
    return true;
}

// ============================================================================
// HIDKeyboardDriver Implementation
// ============================================================================

HIDKeyboardDriver::HIDKeyboardDriver() = default;

HIDKeyboardDriver::~HIDKeyboardDriver() {
    shutdown();
}

Result HIDKeyboardDriver::initialize() {
    auto result = findDevice();
    if (!result.ok()) {
        return result;
    }
    
    m_initialized = true;
    return {ErrorCode::Success, "HID keyboard driver initialized"};
}

void HIDKeyboardDriver::shutdown() {
    if (m_hidFd >= 0) {
        close(m_hidFd);
        m_hidFd = -1;
    }
    m_initialized = false;
}

bool HIDKeyboardDriver::isInitialized() const {
    return m_initialized;
}

Result HIDKeyboardDriver::findDevice() {
    // Supported VID/PID combinations for Clevo/Tongfang RGB keyboards
    struct DeviceId {
        uint16_t vid;
        uint16_t pid;
        const char* name;
    };
    
    static const DeviceId supportedDevices[] = {
        {0x1044, 0x7A38, "Clevo RGB Keyboard"},
        {0x1044, 0x7A39, "Clevo RGB Keyboard v2"},
        {0x048D, 0xCE00, "ITE RGB Keyboard"},
        {0x048D, 0x6004, "ITE RGB Keyboard v2"},
        {0x1A2C, 0x2D23, "Tongfang RGB Keyboard"},
    };
    
    // Scan /dev/hidraw* devices
    DIR* dir = opendir("/dev");
    if (!dir) {
        return {ErrorCode::DriverNotLoaded, "Could not open /dev"};
    }
    
    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (strncmp(entry->d_name, "hidraw", 6) != 0) {
            continue;
        }
        
        std::string path = std::string("/dev/") + entry->d_name;
        int fd = open(path.c_str(), O_RDWR);
        if (fd < 0) {
            continue;
        }
        
        // Get device info
        struct hidraw_devinfo info;
        if (ioctl(fd, HIDIOCGRAWINFO, &info) < 0) {
            close(fd);
            continue;
        }
        
        // Check against supported devices
        for (const auto& dev : supportedDevices) {
            if (info.vendor == dev.vid && info.product == dev.pid) {
                m_hidFd = fd;
                m_devicePath = path;
                closedir(dir);
                return {ErrorCode::Success, 
                        std::string("Found ") + dev.name + " at " + path};
            }
        }
        
        close(fd);
    }
    
    closedir(dir);
    return {ErrorCode::HardwareNotSupported, 
            "No compatible RGB keyboard found"};
}

Result HIDKeyboardDriver::sendHIDReport(const uint8_t* data, size_t length) {
    if (m_hidFd < 0) {
        return {ErrorCode::ECAccessDenied, "HID device not open"};
    }
    
    ssize_t written = write(m_hidFd, data, length);
    if (written < 0) {
        return {ErrorCode::ECWriteError, "Failed to write HID report"};
    }
    
    if (static_cast<size_t>(written) != length) {
        return {ErrorCode::ECWriteError, "Incomplete HID report write"};
    }
    
    return {ErrorCode::Success, ""};
}

Result HIDKeyboardDriver::setEnabled(bool enabled) {
    // HID report format for enabling/disabling keyboard backlight
    // This needs to be verified on actual hardware
    uint8_t report[] = {
        0x08,           // Report ID
        0x02,           // Command: Set enable state
        enabled ? 0x01 : 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00
    };
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::setBrightness(uint8_t brightness) {
    // Clamp to 0-100
    brightness = std::min(brightness, static_cast<uint8_t>(100));
    
    // Map to hardware range (typically 0-36 or 0-63)
    uint8_t hwBrightness = (brightness * 36) / 100;
    
    uint8_t report[] = {
        0x08,           // Report ID
        0x03,           // Command: Set brightness
        hwBrightness,
        0x00, 0x00, 0x00, 0x00, 0x00
    };
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::setZoneColor(uint8_t zone, const RGBColor& color) {
    if (zone >= getZoneCount()) {
        return {ErrorCode::InvalidParameter, "Invalid zone index"};
    }
    
    uint8_t report[] = {
        0x08,           // Report ID
        0x04,           // Command: Set zone color
        zone,           // Zone index
        color.r,
        color.g,
        color.b,
        0x00, 0x00
    };
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::setAllZonesColor(const RGBColor& color) {
    // Set color for all zones at once
    uint8_t report[] = {
        0x08,           // Report ID
        0x05,           // Command: Set all zones
        color.r,
        color.g,
        color.b,
        0x00, 0x00, 0x00
    };
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::setEffect(KeyboardEffect effect, uint8_t speed, uint8_t direction) {
    uint8_t report[] = {
        0x08,           // Report ID
        0x06,           // Command: Set effect
        static_cast<uint8_t>(effect),
        speed,
        direction,
        0x00, 0x00, 0x00
    };
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::setLightbarEnabled(bool enabled) {
    if (!m_hasLightbar) {
        return {ErrorCode::HardwareNotSupported, "No lightbar on this device"};
    }
    
    uint8_t report[] = {
        0x08,           // Report ID
        0x10,           // Command: Lightbar control
        enabled ? 0x01 : 0x00,
        0x00, 0x00, 0x00, 0x00, 0x00
    };
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::setLightbarColor(const RGBColor& color) {
    if (!m_hasLightbar) {
        return {ErrorCode::HardwareNotSupported, "No lightbar on this device"};
    }
    
    uint8_t report[] = {
        0x08,           // Report ID
        0x11,           // Command: Lightbar color
        color.r,
        color.g,
        color.b,
        0x00, 0x00, 0x00
    };
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::setLightbarEffect(KeyboardEffect effect) {
    if (!m_hasLightbar) {
        return {ErrorCode::HardwareNotSupported, "No lightbar on this device"};
    }
    
    uint8_t report[] = {
        0x08,           // Report ID
        0x12,           // Command: Lightbar effect
        static_cast<uint8_t>(effect),
        0x00, 0x00, 0x00, 0x00, 0x00
    };
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::setKeyColor(KeyCode key, const RGBColor& color) {
    if (!m_hasPerKeyRGB) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    m_keyColors.setKeyColor(key, color);
    m_keyColorsDirty = true;
    
    return {ErrorCode::Success, ""};
}

Result HIDKeyboardDriver::setAllKeysColor(const KeyColorMap& colorMap) {
    if (!m_hasPerKeyRGB) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    m_keyColors = colorMap;
    m_keyColorsDirty = true;
    
    return {ErrorCode::Success, ""};
}

Result HIDKeyboardDriver::sendPerKeyPacket(uint8_t startKey, const RGBColor* colors, uint8_t count) {
    // Per-key packet format (typical Clevo/ITE format):
    // Report ID: 0x09 (per-key command)
    // Byte 1: Command 0x20 (per-key color)
    // Byte 2: Starting key index
    // Byte 3: Number of keys
    // Bytes 4+: RGB data (3 bytes per key)
    
    // Maximum keys per packet (limited by HID report size, typically 64 bytes)
    constexpr uint8_t MAX_KEYS_PER_PACKET = 18;  // (64 - 4) / 3 = 20, use 18 for safety
    
    if (count > MAX_KEYS_PER_PACKET) {
        count = MAX_KEYS_PER_PACKET;
    }
    
    uint8_t report[64] = {0};
    report[0] = 0x09;                  // Report ID for per-key
    report[1] = 0x20;                  // Command: Per-key color
    report[2] = startKey;              // Starting key index
    report[3] = count;                 // Number of keys
    
    // Fill RGB data
    for (uint8_t i = 0; i < count; i++) {
        report[4 + i * 3 + 0] = colors[i].r;
        report[4 + i * 3 + 1] = colors[i].g;
        report[4 + i * 3 + 2] = colors[i].b;
    }
    
    return sendHIDReport(report, sizeof(report));
}

Result HIDKeyboardDriver::applyPerKeyColors() {
    if (!m_hasPerKeyRGB) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    if (!m_keyColorsDirty) {
        return {ErrorCode::Success, "No changes to apply"};
    }
    
    const auto& colors = m_keyColors.getData();
    constexpr uint8_t KEYS_PER_PACKET = 18;
    
    // Send colors in batches
    for (size_t i = 0; i < colors.size(); i += KEYS_PER_PACKET) {
        uint8_t remaining = std::min(
            static_cast<size_t>(KEYS_PER_PACKET),
            colors.size() - i
        );
        
        auto result = sendPerKeyPacket(
            static_cast<uint8_t>(i),
            &colors[i],
            remaining
        );
        
        if (!result.ok()) {
            return result;
        }
        
        // Small delay between packets to prevent buffer overflow
        usleep(1000);  // 1ms
    }
    
    // Send apply command
    uint8_t applyReport[] = {
        0x09,           // Report ID
        0x21,           // Command: Apply per-key colors
        0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    };
    
    auto result = sendHIDReport(applyReport, sizeof(applyReport));
    if (result.ok()) {
        m_keyColorsDirty = false;
    }
    
    return result;
}

// ============================================================================
// ECKeyboardDriver Implementation
// ============================================================================

ECKeyboardDriver::ECKeyboardDriver(ECController& ec) : m_ec(ec) {
}

ECKeyboardDriver::~ECKeyboardDriver() {
    shutdown();
}

Result ECKeyboardDriver::initialize() {
    if (!m_ec.isInitialized()) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    m_initialized = true;
    return {ErrorCode::Success, "EC keyboard driver initialized"};
}

void ECKeyboardDriver::shutdown() {
    m_initialized = false;
}

bool ECKeyboardDriver::isInitialized() const {
    return m_initialized;
}

Result ECKeyboardDriver::setEnabled(bool enabled) {
    // Write to EC keyboard control register
    // Implementation depends on specific EC firmware
    return {ErrorCode::Success, ""};
}

Result ECKeyboardDriver::setBrightness(uint8_t brightness) {
    return {ErrorCode::Success, ""};
}

Result ECKeyboardDriver::setZoneColor(uint8_t zone, const RGBColor& color) {
    return {ErrorCode::Success, ""};
}

Result ECKeyboardDriver::setAllZonesColor(const RGBColor& color) {
    return {ErrorCode::Success, ""};
}

Result ECKeyboardDriver::setEffect(KeyboardEffect effect, uint8_t speed, uint8_t direction) {
    return {ErrorCode::Success, ""};
}

Result ECKeyboardDriver::setLightbarEnabled(bool enabled) {
    return {ErrorCode::Success, ""};
}

Result ECKeyboardDriver::setLightbarColor(const RGBColor& color) {
    return {ErrorCode::Success, ""};
}

Result ECKeyboardDriver::setLightbarEffect(KeyboardEffect effect) {
    return {ErrorCode::Success, ""};
}

Result ECKeyboardDriver::setKeyColor(KeyCode key, const RGBColor& color) {
    return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported on EC driver"};
}

Result ECKeyboardDriver::setAllKeysColor(const KeyColorMap& colorMap) {
    return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported on EC driver"};
}

Result ECKeyboardDriver::applyPerKeyColors() {
    return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported on EC driver"};
}

// ============================================================================
// KeyboardController Implementation
// ============================================================================

KeyboardController::KeyboardController() = default;

KeyboardController::~KeyboardController() {
    shutdown();
}

Result KeyboardController::initialize() {
    if (!m_driver) {
        // Try HID driver first
        auto hidDriver = std::make_unique<HIDKeyboardDriver>();
        auto result = hidDriver->initialize();
        
        if (result.ok()) {
            m_driver = std::move(hidDriver);
        } else {
            return result;
        }
    }
    
    m_animator = std::make_unique<RGBEffectAnimator>(*m_driver);
    m_initialized = true;
    
    return {ErrorCode::Success, "Keyboard controller initialized"};
}

void KeyboardController::shutdown() {
    if (m_animator) {
        m_animator->stopEffect();
    }
    
    if (m_driver) {
        m_driver->shutdown();
    }
    
    m_initialized = false;
}

bool KeyboardController::isInitialized() const {
    return m_initialized;
}

Result KeyboardController::setEnabled(bool enabled) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    m_config.enabled = enabled;
    return m_driver->setEnabled(enabled);
}

Result KeyboardController::setBrightness(uint8_t brightness) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    m_config.brightness = brightness;
    return m_driver->setBrightness(brightness);
}

Result KeyboardController::setColor(const RGBColor& color) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    return m_driver->setAllZonesColor(color);
}

Result KeyboardController::setZoneColor(uint8_t zone, const RGBColor& color) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    if (zone < m_config.zones.size()) {
        m_config.zones[zone].color = color;
    }
    
    return m_driver->setZoneColor(zone, color);
}

Result KeyboardController::setEffect(KeyboardEffect effect) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    m_config.effect = effect;
    
    // Stop software animation if running
    if (m_animator->isRunning()) {
        m_animator->stopEffect();
    }
    
    return m_driver->setEffect(effect, m_config.speed, 0);
}

Result KeyboardController::setEffectSpeed(uint8_t speed) {
    m_config.speed = speed;
    return m_driver->setEffect(m_config.effect, speed, 0);
}

Result KeyboardController::setLightbarEnabled(bool enabled) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    m_config.lightbar_enabled = enabled;
    return m_driver->setLightbarEnabled(enabled);
}

Result KeyboardController::setLightbarColor(const RGBColor& color) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    m_config.lightbar_color = color;
    return m_driver->setLightbarColor(color);
}

void KeyboardController::setDriver(std::unique_ptr<IKeyboardDriver> driver) {
    m_driver = std::move(driver);
}

bool KeyboardController::hasPerKeyRGB() const {
    return m_driver && m_driver->hasPerKeyRGB();
}

Result KeyboardController::setKeyColor(KeyCode key, const RGBColor& color) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    if (!m_driver->hasPerKeyRGB()) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    m_keyColors.setKeyColor(key, color);
    m_perKeyMode = true;
    
    return m_driver->setKeyColor(key, color);
}

Result KeyboardController::setKeyColor(const std::string& keyName, const RGBColor& color) {
    KeyCode key = getKeyCode(keyName);
    return setKeyColor(key, color);
}

Result KeyboardController::setMultipleKeys(const std::vector<KeyColor>& keys) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    if (!m_driver->hasPerKeyRGB()) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    for (const auto& kc : keys) {
        m_keyColors.setKeyColor(kc.key, kc.color);
        m_driver->setKeyColor(kc.key, kc.color);
    }
    
    m_perKeyMode = true;
    return {ErrorCode::Success, ""};
}

Result KeyboardController::setAllKeys(const KeyColorMap& colorMap) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    if (!m_driver->hasPerKeyRGB()) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    m_keyColors = colorMap;
    m_perKeyMode = true;
    
    return m_driver->setAllKeysColor(colorMap);
}

Result KeyboardController::applyKeyColors() {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Not initialized"};
    }
    
    return m_driver->applyPerKeyColors();
}

Result KeyboardController::applyPresetGaming() {
    if (!m_driver->hasPerKeyRGB()) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    m_keyColors.applyGamingHighlight();
    m_perKeyMode = true;
    
    auto result = m_driver->setAllKeysColor(m_keyColors);
    if (!result.ok()) return result;
    
    return m_driver->applyPerKeyColors();
}

Result KeyboardController::applyPresetRainbow() {
    if (!m_driver->hasPerKeyRGB()) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    m_keyColors.applyRainbow();
    m_perKeyMode = true;
    
    auto result = m_driver->setAllKeysColor(m_keyColors);
    if (!result.ok()) return result;
    
    return m_driver->applyPerKeyColors();
}

Result KeyboardController::applyPresetCustom(const std::string& presetPath) {
    if (!m_driver->hasPerKeyRGB()) {
        return {ErrorCode::HardwareNotSupported, "Per-key RGB not supported"};
    }
    
    if (!m_keyColors.loadFromFile(presetPath)) {
        return {ErrorCode::FileNotFound, "Failed to load preset file"};
    }
    
    m_perKeyMode = true;
    
    auto result = m_driver->setAllKeysColor(m_keyColors);
    if (!result.ok()) return result;
    
    return m_driver->applyPerKeyColors();
}

const KeyColorMap& KeyboardController::getKeyColorMap() const {
    return m_keyColors;
}

RGBColor KeyboardController::getKeyColor(KeyCode key) const {
    return m_keyColors.getKeyColor(key);
}

// ============================================================================
// RGBEffectAnimator Implementation
// ============================================================================

RGBEffectAnimator::RGBEffectAnimator(IKeyboardDriver& driver) 
    : m_driver(driver) {
}

RGBEffectAnimator::~RGBEffectAnimator() {
    stopEffect();
}

Result RGBEffectAnimator::startEffect(KeyboardEffect effect, uint8_t speed) {
    if (m_running) {
        stopEffect();
    }
    
    m_currentEffect = effect;
    m_speed = speed;
    m_running = true;
    
    m_animThread = std::thread([this]() { animationLoop(); });
    
    return {ErrorCode::Success, "Animation started"};
}

void RGBEffectAnimator::stopEffect() {
    m_running = false;
    
    if (m_animThread.joinable()) {
        m_animThread.join();
    }
}

bool RGBEffectAnimator::isRunning() const {
    return m_running;
}

void RGBEffectAnimator::setColors(const std::vector<RGBColor>& colors) {
    m_colors = colors;
}

void RGBEffectAnimator::animationLoop() {
    uint32_t frame = 0;
    
    while (m_running) {
        switch (m_currentEffect) {
            case KeyboardEffect::Breathing:
                renderBreathing(frame);
                break;
            case KeyboardEffect::Wave:
                renderWave(frame);
                break;
            case KeyboardEffect::Rainbow:
                renderRainbow(frame);
                break;
            default:
                break;
        }
        
        frame++;
        
        // Delay based on speed (1-10, where 10 is fastest)
        int delayMs = 100 - (m_speed * 9);
        std::this_thread::sleep_for(std::chrono::milliseconds(delayMs));
    }
}

void RGBEffectAnimator::renderBreathing(uint32_t frame) {
    // Sine wave breathing effect
    float phase = (frame % 100) / 100.0f * 3.14159f * 2;
    float intensity = (sin(phase) + 1.0f) / 2.0f;
    
    RGBColor baseColor = m_colors.empty() ? RGBColor(255, 0, 0) : m_colors[0];
    RGBColor color(
        baseColor.r * intensity,
        baseColor.g * intensity,
        baseColor.b * intensity
    );
    
    m_driver.setAllZonesColor(color);
}

void RGBEffectAnimator::renderWave(uint32_t frame) {
    // Wave effect across zones
    for (uint8_t zone = 0; zone < m_driver.getZoneCount(); zone++) {
        float phase = (frame + zone * 25) % 100 / 100.0f * 3.14159f * 2;
        float intensity = (sin(phase) + 1.0f) / 2.0f;
        
        RGBColor baseColor = m_colors.empty() ? RGBColor(0, 255, 255) : m_colors[0];
        RGBColor color(
            baseColor.r * intensity,
            baseColor.g * intensity,
            baseColor.b * intensity
        );
        
        m_driver.setZoneColor(zone, color);
    }
}

void RGBEffectAnimator::renderRainbow(uint32_t frame) {
    // Rainbow cycling effect
    for (uint8_t zone = 0; zone < m_driver.getZoneCount(); zone++) {
        uint8_t hue = (frame * 2 + zone * 64) % 256;
        
        // HSV to RGB (simplified)
        uint8_t region = hue / 43;
        uint8_t remainder = (hue - (region * 43)) * 6;
        
        uint8_t p = 0;
        uint8_t q = 255 - remainder;
        uint8_t t = remainder;
        
        RGBColor color;
        switch (region) {
            case 0: color = RGBColor(255, t, p); break;
            case 1: color = RGBColor(q, 255, p); break;
            case 2: color = RGBColor(p, 255, t); break;
            case 3: color = RGBColor(p, q, 255); break;
            case 4: color = RGBColor(t, p, 255); break;
            default: color = RGBColor(255, p, q); break;
        }
        
        m_driver.setZoneColor(zone, color);
    }
}

} // namespace revolt
