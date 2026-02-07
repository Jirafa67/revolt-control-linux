#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <array>
#include <optional>

namespace revolt {

// Performance modes matching Windows application
enum class PerformanceMode : uint8_t {
    Office = 0,
    Gaming = 1,
    Turbo = 2,
    Silent = 3,
    Balance = 4,
    Mode20dB = 5,
    Custom = 6
};

// Fan identifiers
enum class FanType : uint8_t {
    CPU = 0,
    GPU = 1
};

// Keyboard RGB effects
enum class KeyboardEffect : uint8_t {
    Static = 0,
    Breathing = 1,
    Wave = 2,
    Rainbow = 3,
    Reactive = 4,
    Ripple = 5,
    Marquee = 6,
    Raindrop = 7,
    Aurora = 8,
    Spark = 9
};

// RGB Color
struct RGBColor {
    uint8_t r = 0;
    uint8_t g = 0;
    uint8_t b = 0;
    
    RGBColor() = default;
    RGBColor(uint8_t red, uint8_t green, uint8_t blue) 
        : r(red), g(green), b(blue) {}
    
    static RGBColor fromHex(uint32_t hex) {
        return RGBColor(
            (hex >> 16) & 0xFF,
            (hex >> 8) & 0xFF,
            hex & 0xFF
        );
    }
    
    uint32_t toHex() const {
        return (r << 16) | (g << 8) | b;
    }
};

// Fan curve point (matching Windows JSON format)
struct FanCurvePoint {
    uint8_t id;           // Point ID (0-15)
    uint8_t up_temp;      // Temperature to increase speed (UpT)
    uint8_t down_temp;    // Temperature to decrease speed (DownT) - hysteresis
    uint8_t duty;         // Fan duty cycle 0-100%
};

// Complete fan curve
struct FanCurve {
    std::vector<FanCurvePoint> cpu_curve;
    std::vector<FanCurvePoint> gpu_curve;
    std::string name;
    bool activated = true;
};

// Power configuration
struct PowerConfig {
    uint32_t pl1 = 0;           // Power Limit 1 (sustained)
    uint32_t pl2 = 0;           // Power Limit 2 (burst)
    uint32_t pl1_dc = 0;        // PL1 on battery
    uint32_t pl2_dc = 0;        // PL2 on battery
    int8_t tcc_offset = 0;      // Thermal Control Circuit offset
    uint8_t dynamic_boost = 0;  // NVIDIA Dynamic Boost
    bool whisper_mode = false;  // Whisper Mode enabled
};

// System temperatures
struct SystemTemperatures {
    int cpu_temp = 0;
    int gpu_temp = 0;
    int ssd_temp = 0;
    int ambient_temp = 0;
};

// Fan speeds
struct FanSpeeds {
    int cpu_rpm = 0;
    int gpu_rpm = 0;
    int cpu_duty = 0;  // 0-100%
    int gpu_duty = 0;  // 0-100%
};

// Battery status
struct BatteryStatus {
    int percentage = 0;
    bool charging = false;
    bool ac_connected = false;
    int health_percent = 100;
    
    enum class ProtectionMode {
        HighCapacity = 0,    // Full charge
        Balanced = 1,        // ~80% max
        Stationary = 2       // ~60% max for longevity
    };
    ProtectionMode protection_mode = ProtectionMode::HighCapacity;
};

// Keyboard zone (4-zone keyboard)
struct KeyboardZone {
    uint8_t zone_id;
    RGBColor color;
    uint8_t brightness = 100;  // 0-100%
};

// Keyboard configuration
struct KeyboardConfig {
    bool enabled = true;
    KeyboardEffect effect = KeyboardEffect::Static;
    uint8_t brightness = 100;  // 0-100%
    uint8_t speed = 5;         // Effect speed 1-10
    uint8_t direction = 0;     // Effect direction
    std::array<KeyboardZone, 4> zones;
    
    // Light bar
    bool lightbar_enabled = true;
    RGBColor lightbar_color;
};

// Complete system status
struct SystemStatus {
    PerformanceMode current_mode;
    SystemTemperatures temps;
    FanSpeeds fans;
    BatteryStatus battery;
    KeyboardConfig keyboard;
    PowerConfig power;
    bool dgpu_active = false;
};

// Hardware info
struct HardwareInfo {
    std::string model_code;      // e.g., "PH4AQxx"
    std::string bios_version;
    std::string ec_version;
    bool has_dgpu = false;
    bool has_rgb_keyboard = false;
    bool has_lightbar = false;
    uint8_t keyboard_zones = 4;
};

// Error types
enum class ErrorCode {
    Success = 0,
    ECAccessDenied,
    ECReadError,
    ECWriteError,
    HardwareNotSupported,
    InvalidParameter,
    ConfigLoadError,
    ConfigSaveError,
    DriverNotLoaded
};

struct Result {
    ErrorCode code = ErrorCode::Success;
    std::string message;
    
    bool ok() const { return code == ErrorCode::Success; }
    operator bool() const { return ok(); }
};

} // namespace revolt
