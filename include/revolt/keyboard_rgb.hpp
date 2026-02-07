#pragma once

#include "types.hpp"
#include <string>
#include <vector>
#include <map>
#include <memory>
#include <thread>
#include <atomic>
#include <array>

namespace revolt {

// ============================================================================
// Per-Key RGB Definitions
// ============================================================================

/**
 * Key codes for per-key RGB control
 * Based on standard keyboard layout
 */
enum class KeyCode : uint8_t {
    // Function row
    KEY_ESC = 0x00,
    KEY_F1 = 0x01, KEY_F2 = 0x02, KEY_F3 = 0x03, KEY_F4 = 0x04,
    KEY_F5 = 0x05, KEY_F6 = 0x06, KEY_F7 = 0x07, KEY_F8 = 0x08,
    KEY_F9 = 0x09, KEY_F10 = 0x0A, KEY_F11 = 0x0B, KEY_F12 = 0x0C,
    KEY_PRTSC = 0x0D, KEY_SCROLL = 0x0E, KEY_PAUSE = 0x0F,
    
    // Number row
    KEY_GRAVE = 0x10,
    KEY_1 = 0x11, KEY_2 = 0x12, KEY_3 = 0x13, KEY_4 = 0x14, KEY_5 = 0x15,
    KEY_6 = 0x16, KEY_7 = 0x17, KEY_8 = 0x18, KEY_9 = 0x19, KEY_0 = 0x1A,
    KEY_MINUS = 0x1B, KEY_EQUAL = 0x1C, KEY_BACKSPACE = 0x1D,
    KEY_INSERT = 0x1E, KEY_HOME = 0x1F, KEY_PAGEUP = 0x20,
    KEY_NUMLOCK = 0x21, KEY_KP_SLASH = 0x22, KEY_KP_ASTERISK = 0x23, KEY_KP_MINUS = 0x24,
    
    // QWERTY row
    KEY_TAB = 0x25,
    KEY_Q = 0x26, KEY_W = 0x27, KEY_E = 0x28, KEY_R = 0x29, KEY_T = 0x2A,
    KEY_Y = 0x2B, KEY_U = 0x2C, KEY_I = 0x2D, KEY_O = 0x2E, KEY_P = 0x2F,
    KEY_LBRACKET = 0x30, KEY_RBRACKET = 0x31, KEY_BACKSLASH = 0x32,
    KEY_DELETE = 0x33, KEY_END = 0x34, KEY_PAGEDOWN = 0x35,
    KEY_KP_7 = 0x36, KEY_KP_8 = 0x37, KEY_KP_9 = 0x38, KEY_KP_PLUS = 0x39,
    
    // Home row
    KEY_CAPS = 0x3A,
    KEY_A = 0x3B, KEY_S = 0x3C, KEY_D = 0x3D, KEY_F = 0x3E, KEY_G = 0x3F,
    KEY_H = 0x40, KEY_J = 0x41, KEY_K = 0x42, KEY_L = 0x43,
    KEY_SEMICOLON = 0x44, KEY_APOSTROPHE = 0x45, KEY_ENTER = 0x46,
    KEY_KP_4 = 0x47, KEY_KP_5 = 0x48, KEY_KP_6 = 0x49,
    
    // Bottom row
    KEY_LSHIFT = 0x4A,
    KEY_Z = 0x4B, KEY_X = 0x4C, KEY_C = 0x4D, KEY_V = 0x4E, KEY_B = 0x4F,
    KEY_N = 0x50, KEY_M = 0x51, KEY_COMMA = 0x52, KEY_DOT = 0x53, KEY_SLASH = 0x54,
    KEY_RSHIFT = 0x55,
    KEY_UP = 0x56,
    KEY_KP_1 = 0x57, KEY_KP_2 = 0x58, KEY_KP_3 = 0x59, KEY_KP_ENTER = 0x5A,
    
    // Control row
    KEY_LCTRL = 0x5B, KEY_LMETA = 0x5C, KEY_LALT = 0x5D,
    KEY_SPACE = 0x5E,
    KEY_RALT = 0x5F, KEY_FN = 0x60, KEY_MENU = 0x61, KEY_RCTRL = 0x62,
    KEY_LEFT = 0x63, KEY_DOWN = 0x64, KEY_RIGHT = 0x65,
    KEY_KP_0 = 0x66, KEY_KP_DOT = 0x67,
    
    // Special
    KEY_LOGO = 0x68,  // Laptop logo key if present
    
    KEY_MAX = 0x69
};

/**
 * Get key name from code
 */
const char* getKeyName(KeyCode key);

/**
 * Get key code from name
 */
KeyCode getKeyCode(const std::string& name);

/**
 * Single key color configuration
 */
struct KeyColor {
    KeyCode key;
    RGBColor color;
    
    KeyColor() : key(KeyCode::KEY_ESC), color() {}
    KeyColor(KeyCode k, RGBColor c) : key(k), color(c) {}
};

/**
 * Per-key color map (full keyboard)
 */
class KeyColorMap {
public:
    KeyColorMap();
    
    // Set individual key color
    void setKeyColor(KeyCode key, const RGBColor& color);
    
    // Get individual key color
    RGBColor getKeyColor(KeyCode key) const;
    
    // Set all keys to same color
    void setAllKeys(const RGBColor& color);
    
    // Set row of keys
    void setRow(uint8_t row, const RGBColor& color);
    
    // Set column of keys
    void setColumn(uint8_t col, const RGBColor& color);
    
    // Set WASD keys
    void setWASD(const RGBColor& color);
    
    // Set arrow keys
    void setArrows(const RGBColor& color);
    
    // Set function row
    void setFunctionRow(const RGBColor& color);
    
    // Set numpad
    void setNumpad(const RGBColor& color);
    
    // Get raw color data for HID transfer
    const std::array<RGBColor, static_cast<size_t>(KeyCode::KEY_MAX)>& getData() const;
    
    // Load/save from file
    bool loadFromFile(const std::string& path);
    bool saveToFile(const std::string& path) const;
    
    // Preset patterns
    void applyGradientHorizontal(const RGBColor& left, const RGBColor& right);
    void applyGradientVertical(const RGBColor& top, const RGBColor& bottom);
    void applyRainbow();
    void applyGamingHighlight(); // Highlights WASD, arrows, etc
    
private:
    std::array<RGBColor, static_cast<size_t>(KeyCode::KEY_MAX)> m_colors;
    
    // Key position map for gradients (row, col)
    static const std::map<KeyCode, std::pair<uint8_t, uint8_t>> s_keyPositions;
};

/**
 * Interface for keyboard RGB control
 * Different keyboards may use different protocols (HID, EC, etc.)
 */
class IKeyboardDriver {
public:
    virtual ~IKeyboardDriver() = default;
    
    virtual Result initialize() = 0;
    virtual void shutdown() = 0;
    virtual bool isInitialized() const = 0;
    
    virtual uint8_t getZoneCount() const = 0;
    virtual bool hasLightbar() const = 0;
    virtual bool hasPerKeyRGB() const = 0;
    
    virtual Result setEnabled(bool enabled) = 0;
    virtual Result setBrightness(uint8_t brightness) = 0;
    virtual Result setZoneColor(uint8_t zone, const RGBColor& color) = 0;
    virtual Result setAllZonesColor(const RGBColor& color) = 0;
    virtual Result setEffect(KeyboardEffect effect, uint8_t speed, uint8_t direction) = 0;
    
    // Per-key RGB control
    virtual Result setKeyColor(KeyCode key, const RGBColor& color) = 0;
    virtual Result setAllKeysColor(const KeyColorMap& colorMap) = 0;
    virtual Result applyPerKeyColors() = 0;  // Flush buffered per-key colors
    
    // Light bar control
    virtual Result setLightbarEnabled(bool enabled) = 0;
    virtual Result setLightbarColor(const RGBColor& color) = 0;
    virtual Result setLightbarEffect(KeyboardEffect effect) = 0;
};

/**
 * HID-based keyboard driver
 * For keyboards controlled via USB HID reports
 */
class HIDKeyboardDriver : public IKeyboardDriver {
public:
    HIDKeyboardDriver();
    ~HIDKeyboardDriver() override;
    
    Result initialize() override;
    void shutdown() override;
    bool isInitialized() const override;
    
    uint8_t getZoneCount() const override { return 4; }
    bool hasLightbar() const override { return m_hasLightbar; }
    bool hasPerKeyRGB() const override { return m_hasPerKeyRGB; }
    
    Result setEnabled(bool enabled) override;
    Result setBrightness(uint8_t brightness) override;
    Result setZoneColor(uint8_t zone, const RGBColor& color) override;
    Result setAllZonesColor(const RGBColor& color) override;
    Result setEffect(KeyboardEffect effect, uint8_t speed, uint8_t direction) override;
    
    // Per-key RGB
    Result setKeyColor(KeyCode key, const RGBColor& color) override;
    Result setAllKeysColor(const KeyColorMap& colorMap) override;
    Result applyPerKeyColors() override;
    
    Result setLightbarEnabled(bool enabled) override;
    Result setLightbarColor(const RGBColor& color) override;
    Result setLightbarEffect(KeyboardEffect effect) override;
    
private:
    int m_hidFd = -1;
    bool m_initialized = false;
    bool m_hasLightbar = false;
    bool m_hasPerKeyRGB = false;
    std::string m_devicePath;
    
    // Per-key color buffer
    KeyColorMap m_keyColors;
    bool m_keyColorsDirty = false;
    
    // Supported USB VID/PIDs
    static constexpr uint16_t CLEVO_VID = 0x1044;
    static constexpr uint16_t KEYBOARD_PID = 0x7A38;  // Common Clevo RGB keyboard
    
    Result findDevice();
    Result sendHIDReport(const uint8_t* data, size_t length);
    Result sendPerKeyPacket(uint8_t startKey, const RGBColor* colors, uint8_t count);
};

/**
 * EC-based keyboard driver
 * For keyboards controlled via Embedded Controller registers
 */
class ECKeyboardDriver : public IKeyboardDriver {
public:
    ECKeyboardDriver(class ECController& ec);
    ~ECKeyboardDriver() override;
    
    Result initialize() override;
    void shutdown() override;
    bool isInitialized() const override;
    
    uint8_t getZoneCount() const override { return 4; }
    bool hasLightbar() const override { return true; }
    bool hasPerKeyRGB() const override { return false; }  // EC usually zone-only
    
    Result setEnabled(bool enabled) override;
    Result setBrightness(uint8_t brightness) override;
    Result setZoneColor(uint8_t zone, const RGBColor& color) override;
    Result setAllZonesColor(const RGBColor& color) override;
    Result setEffect(KeyboardEffect effect, uint8_t speed, uint8_t direction) override;
    
    // Per-key (not supported on EC driver)
    Result setKeyColor(KeyCode key, const RGBColor& color) override;
    Result setAllKeysColor(const KeyColorMap& colorMap) override;
    Result applyPerKeyColors() override;
    
    Result setLightbarEnabled(bool enabled) override;
    Result setLightbarColor(const RGBColor& color) override;
    Result setLightbarEffect(KeyboardEffect effect) override;
    
private:
    ECController& m_ec;
    bool m_initialized = false;
    
    // EC registers for keyboard control (need verification on real hardware)
    static constexpr uint8_t EC_REG_KB_CTRL = 0x40;
    static constexpr uint8_t EC_REG_KB_BRIGHTNESS = 0x41;
    static constexpr uint8_t EC_REG_KB_EFFECT = 0x42;
    static constexpr uint8_t EC_REG_KB_SPEED = 0x43;
    static constexpr uint8_t EC_REG_KB_ZONE1_R = 0x44;
    // ... zones continue
    static constexpr uint8_t EC_REG_LIGHTBAR_CTRL = 0x50;
};

/**
 * RGB Effect animator
 * For software-based effects when hardware doesn't support them
 */
class RGBEffectAnimator {
public:
    RGBEffectAnimator(IKeyboardDriver& driver);
    ~RGBEffectAnimator();
    
    Result startEffect(KeyboardEffect effect, uint8_t speed);
    void stopEffect();
    bool isRunning() const;
    
    // Set colors for effects that need them
    void setColors(const std::vector<RGBColor>& colors);
    
private:
    IKeyboardDriver& m_driver;
    std::atomic<bool> m_running{false};
    std::thread m_animThread;
    KeyboardEffect m_currentEffect;
    uint8_t m_speed;
    std::vector<RGBColor> m_colors;
    
    void animationLoop();
    void renderBreathing(uint32_t frame);
    void renderWave(uint32_t frame);
    void renderRainbow(uint32_t frame);
};

/**
 * Main keyboard controller class
 */
class KeyboardController {
public:
    KeyboardController();
    ~KeyboardController();
    
    Result initialize();
    void shutdown();
    bool isInitialized() const;
    
    // Configuration
    Result loadConfig(const KeyboardConfig& config);
    KeyboardConfig getConfig() const;
    Result saveConfig();
    
    // Control
    Result setEnabled(bool enabled);
    Result setBrightness(uint8_t brightness);
    Result setColor(const RGBColor& color);
    Result setZoneColor(uint8_t zone, const RGBColor& color);
    Result setEffect(KeyboardEffect effect);
    Result setEffectSpeed(uint8_t speed);
    
    // Per-key RGB control
    bool hasPerKeyRGB() const;
    Result setKeyColor(KeyCode key, const RGBColor& color);
    Result setKeyColor(const std::string& keyName, const RGBColor& color);
    Result setMultipleKeys(const std::vector<KeyColor>& keys);
    Result setAllKeys(const KeyColorMap& colorMap);
    Result applyKeyColors();
    
    // Per-key presets
    Result applyPresetGaming();      // WASD, arrows highlighted
    Result applyPresetRainbow();     // Rainbow gradient
    Result applyPresetCustom(const std::string& presetPath);
    
    // Get current per-key colors
    const KeyColorMap& getKeyColorMap() const;
    RGBColor getKeyColor(KeyCode key) const;
    
    // Light bar
    Result setLightbarEnabled(bool enabled);
    Result setLightbarColor(const RGBColor& color);
    
    // Get current state
    bool isEnabled() const;
    uint8_t getBrightness() const;
    KeyboardEffect getCurrentEffect() const;
    
    // Set driver
    void setDriver(std::unique_ptr<IKeyboardDriver> driver);
    
private:
    std::unique_ptr<IKeyboardDriver> m_driver;
    std::unique_ptr<RGBEffectAnimator> m_animator;
    KeyboardConfig m_config;
    KeyColorMap m_keyColors;
    bool m_initialized = false;
    bool m_perKeyMode = false;
};

} // namespace revolt
