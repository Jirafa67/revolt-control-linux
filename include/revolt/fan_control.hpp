#pragma once

#include "types.hpp"
#include "ec_controller.hpp"
#include <string>
#include <vector>
#include <memory>
#include <filesystem>

namespace revolt {

/**
 * Fan profile manager
 * Loads and applies fan curves from JSON configuration files
 */
class FanProfileManager {
public:
    FanProfileManager(ECController& ec);
    ~FanProfileManager();
    
    // Load profiles from directory
    Result loadProfiles(const std::filesystem::path& profileDir);
    
    // Get available profiles
    std::vector<std::string> getProfileNames() const;
    
    // Get profile by name
    std::optional<FanCurve> getProfile(const std::string& name) const;
    
    // Apply a profile
    Result applyProfile(const std::string& name);
    
    // Get current active profile
    std::string getCurrentProfile() const;
    
    // Create custom profile
    Result saveCustomProfile(const std::string& name, const FanCurve& curve);
    
    // Delete custom profile
    Result deleteProfile(const std::string& name);
    
    // Direct fan control (overrides curve temporarily)
    Result setManualFanSpeed(FanType fan, uint8_t duty);
    Result disableManualControl();
    bool isManualControlActive() const;
    
private:
    ECController& m_ec;
    std::vector<FanCurve> m_profiles;
    std::string m_currentProfile;
    std::filesystem::path m_profileDir;
    bool m_manualControl = false;
    
    Result parseProfileJson(const std::filesystem::path& file, FanCurve& curve);
};

/**
 * Fan curve interpolator
 * Calculates target fan duty based on temperature and curve
 */
class FanCurveInterpolator {
public:
    FanCurveInterpolator(const std::vector<FanCurvePoint>& curve);
    
    // Get target duty for given temperature
    uint8_t getDutyForTemp(int temperature) const;
    
    // Check if temperature is rising or falling (for hysteresis)
    uint8_t getDutyWithHysteresis(int temperature, uint8_t currentDuty, bool tempRising) const;
    
private:
    std::vector<FanCurvePoint> m_curve;
};

/**
 * Automatic fan controller daemon
 * Monitors temperatures and adjusts fan speeds accordingly
 */
class FanDaemon {
public:
    FanDaemon(ECController& ec, FanProfileManager& profiles);
    ~FanDaemon();
    
    // Start/stop the daemon
    Result start();
    void stop();
    bool isRunning() const;
    
    // Set update interval (milliseconds)
    void setUpdateInterval(uint32_t ms);
    
    // Set temperature thresholds for alerts
    void setCpuTempAlert(int temp);
    void setGpuTempAlert(int temp);
    
    // Callback for temperature alerts
    using TempAlertCallback = std::function<void(FanType, int)>;
    void setTempAlertCallback(TempAlertCallback callback);
    
private:
    ECController& m_ec;
    FanProfileManager& m_profiles;
    
    bool m_running = false;
    uint32_t m_updateInterval = 1000;  // 1 second default
    int m_cpuTempAlert = 90;
    int m_gpuTempAlert = 85;
    TempAlertCallback m_alertCallback;
    
    // Previous temperatures for hysteresis
    int m_lastCpuTemp = 0;
    int m_lastGpuTemp = 0;
    
    void controlLoop();
};

} // namespace revolt
