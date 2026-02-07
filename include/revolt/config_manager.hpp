#pragma once

#include "types.hpp"
#include <string>
#include <filesystem>
#include <optional>

namespace revolt {

/**
 * Configuration file paths
 */
struct ConfigPaths {
    std::filesystem::path configDir;      // ~/.config/revolt-control/
    std::filesystem::path profilesDir;    // ~/.config/revolt-control/profiles/
    std::filesystem::path mainConfig;     // ~/.config/revolt-control/config.json
    std::filesystem::path systemProfiles; // /usr/share/revolt-control/profiles/
};

/**
 * Application settings
 */
struct AppSettings {
    // General
    bool startMinimized = false;
    bool startWithSystem = true;
    bool showTrayIcon = true;
    std::string language = "en-us";
    std::string theme = "dark";
    
    // Default modes
    PerformanceMode defaultACMode = PerformanceMode::Gaming;
    PerformanceMode defaultDCMode = PerformanceMode::Office;
    std::string defaultFanProfile = "default";
    
    // Fan control
    bool autoFanControl = true;
    uint32_t fanUpdateInterval = 1000;  // ms
    
    // Keyboard
    bool rememberKeyboardState = true;
    bool keyboardOffOnSleep = true;
    uint8_t keyboardIdleTimeout = 10;  // minutes, 0 = disabled
    
    // Alerts
    int cpuTempAlert = 95;
    int gpuTempAlert = 90;
    bool showTempNotifications = true;
    
    // Power
    bool switchModeOnAC = true;
    bool limitBatteryCharge = false;
    BatteryStatus::ProtectionMode batteryMode = BatteryStatus::ProtectionMode::HighCapacity;
};

/**
 * Configuration manager
 * Handles loading/saving settings and profiles
 */
class ConfigManager {
public:
    ConfigManager();
    ~ConfigManager();
    
    // Initialize config paths and load settings
    Result initialize();
    
    // Get paths
    const ConfigPaths& getPaths() const { return m_paths; }
    
    // Settings
    Result loadSettings();
    Result saveSettings();
    AppSettings& getSettings() { return m_settings; }
    const AppSettings& getSettings() const { return m_settings; }
    
    // Fan profiles
    Result loadFanProfiles();
    std::vector<FanCurve> getFanProfiles() const;
    std::optional<FanCurve> getFanProfile(const std::string& name) const;
    Result saveFanProfile(const FanCurve& profile);
    Result deleteFanProfile(const std::string& name);
    
    // Keyboard presets
    Result loadKeyboardPresets();
    std::vector<std::pair<std::string, KeyboardConfig>> getKeyboardPresets() const;
    Result saveKeyboardPreset(const std::string& name, const KeyboardConfig& config);
    
    // Import from Windows registry file
    Result importWindowsKeyboardConfig(const std::filesystem::path& regFile);
    
    // Export/Import full config
    Result exportConfig(const std::filesystem::path& file);
    Result importConfig(const std::filesystem::path& file);
    
private:
    ConfigPaths m_paths;
    AppSettings m_settings;
    std::vector<FanCurve> m_fanProfiles;
    std::vector<std::pair<std::string, KeyboardConfig>> m_keyboardPresets;
    
    Result ensureDirectories();
    Result parseJsonConfig(const std::filesystem::path& file);
    Result writeJsonConfig(const std::filesystem::path& file);
    
    // Parse Windows format fan curve JSON
    FanCurve parseWindowsFanCurve(const std::string& json);
    
    // Parse Windows registry RGB settings
    KeyboardConfig parseWindowsRGBConfig(const std::string& regData);
};

/**
 * Profile auto-switcher
 * Automatically switches profiles based on conditions
 */
class ProfileAutoSwitcher {
public:
    ProfileAutoSwitcher(ConfigManager& config, class ECController& ec);
    ~ProfileAutoSwitcher();
    
    Result start();
    void stop();
    bool isRunning() const;
    
    // Conditions
    void setACProfile(const std::string& fanProfile, PerformanceMode mode);
    void setDCProfile(const std::string& fanProfile, PerformanceMode mode);
    void setGameDetection(bool enabled);
    void addGameProfile(const std::string& executable, 
                        const std::string& fanProfile, 
                        PerformanceMode mode);
    
private:
    ConfigManager& m_config;
    ECController& m_ec;
    bool m_running = false;
    
    std::string m_acFanProfile;
    std::string m_dcFanProfile;
    PerformanceMode m_acMode;
    PerformanceMode m_dcMode;
    
    void monitorLoop();
    bool isOnAC();
    std::string detectRunningGame();
};

} // namespace revolt
