#include "revolt/fan_control.hpp"
#include <fstream>
#include <sstream>
#include <thread>
#include <chrono>
#include <algorithm>

// Simple JSON parsing (for portability, not using external library here)
// In production, use nlohmann/json or similar

namespace revolt {

// ============================================================================
// FanProfileManager Implementation
// ============================================================================

FanProfileManager::FanProfileManager(ECController& ec) : m_ec(ec) {
}

FanProfileManager::~FanProfileManager() {
}

Result FanProfileManager::loadProfiles(const std::filesystem::path& profileDir) {
    m_profileDir = profileDir;
    m_profiles.clear();
    
    if (!std::filesystem::exists(profileDir)) {
        return {ErrorCode::ConfigLoadError, 
                "Profile directory does not exist: " + profileDir.string()};
    }
    
    for (const auto& entry : std::filesystem::directory_iterator(profileDir)) {
        if (entry.path().extension() == ".json") {
            FanCurve curve;
            auto result = parseProfileJson(entry.path(), curve);
            if (result.ok()) {
                m_profiles.push_back(curve);
            }
        }
    }
    
    if (m_profiles.empty()) {
        // Create default profile
        FanCurve defaultCurve;
        defaultCurve.name = "default";
        defaultCurve.activated = true;
        
        // Default CPU curve
        defaultCurve.cpu_curve = {
            {0, 0, 45, 0},
            {1, 54, 50, 25},
            {2, 60, 55, 30},
            {3, 65, 60, 40},
            {4, 70, 65, 50},
            {5, 75, 70, 60},
            {6, 80, 75, 75},
            {7, 85, 80, 100}
        };
        
        // Default GPU curve
        defaultCurve.gpu_curve = {
            {0, 0, 50, 0},
            {1, 55, 50, 25},
            {2, 60, 55, 30},
            {3, 65, 60, 40},
            {4, 70, 65, 50},
            {5, 75, 70, 65},
            {6, 80, 75, 85},
            {7, 85, 80, 100}
        };
        
        m_profiles.push_back(defaultCurve);
    }
    
    return {ErrorCode::Success, 
            "Loaded " + std::to_string(m_profiles.size()) + " profiles"};
}

std::vector<std::string> FanProfileManager::getProfileNames() const {
    std::vector<std::string> names;
    for (const auto& profile : m_profiles) {
        names.push_back(profile.name);
    }
    return names;
}

std::optional<FanCurve> FanProfileManager::getProfile(const std::string& name) const {
    for (const auto& profile : m_profiles) {
        if (profile.name == name) {
            return profile;
        }
    }
    return std::nullopt;
}

Result FanProfileManager::applyProfile(const std::string& name) {
    auto profileOpt = getProfile(name);
    if (!profileOpt) {
        return {ErrorCode::ConfigLoadError, "Profile not found: " + name};
    }
    
    auto result = m_ec.setFanCurve(*profileOpt);
    if (result.ok()) {
        m_currentProfile = name;
    }
    return result;
}

std::string FanProfileManager::getCurrentProfile() const {
    return m_currentProfile;
}

Result FanProfileManager::saveCustomProfile(const std::string& name, const FanCurve& curve) {
    if (m_profileDir.empty()) {
        return {ErrorCode::ConfigSaveError, "Profile directory not set"};
    }
    
    auto path = m_profileDir / (name + ".json");
    
    std::ofstream file(path);
    if (!file) {
        return {ErrorCode::ConfigSaveError, "Could not create profile file"};
    }
    
    // Write JSON
    file << "{\n";
    file << "  \"Activated\": " << (curve.activated ? "true" : "false") << ",\n";
    file << "  \"Name\": \"" << name << "\",\n";
    file << "  \"CPU\": [\n";
    
    for (size_t i = 0; i < curve.cpu_curve.size(); i++) {
        const auto& p = curve.cpu_curve[i];
        file << "    {\"ID\": " << (int)p.id 
             << ", \"UpT\": " << (int)p.up_temp 
             << ", \"DownT\": " << (int)p.down_temp 
             << ", \"Duty\": " << (int)p.duty << "}";
        if (i < curve.cpu_curve.size() - 1) file << ",";
        file << "\n";
    }
    file << "  ],\n";
    
    file << "  \"GPU\": [\n";
    for (size_t i = 0; i < curve.gpu_curve.size(); i++) {
        const auto& p = curve.gpu_curve[i];
        file << "    {\"ID\": " << (int)p.id 
             << ", \"UpT\": " << (int)p.up_temp 
             << ", \"DownT\": " << (int)p.down_temp 
             << ", \"Duty\": " << (int)p.duty << "}";
        if (i < curve.gpu_curve.size() - 1) file << ",";
        file << "\n";
    }
    file << "  ]\n";
    file << "}\n";
    
    file.close();
    
    // Add to loaded profiles
    FanCurve newCurve = curve;
    newCurve.name = name;
    m_profiles.push_back(newCurve);
    
    return {ErrorCode::Success, "Profile saved"};
}

Result FanProfileManager::deleteProfile(const std::string& name) {
    if (name == "default") {
        return {ErrorCode::InvalidParameter, "Cannot delete default profile"};
    }
    
    auto path = m_profileDir / (name + ".json");
    
    if (std::filesystem::exists(path)) {
        std::filesystem::remove(path);
    }
    
    m_profiles.erase(
        std::remove_if(m_profiles.begin(), m_profiles.end(),
            [&name](const FanCurve& c) { return c.name == name; }),
        m_profiles.end()
    );
    
    return {ErrorCode::Success, "Profile deleted"};
}

Result FanProfileManager::setManualFanSpeed(FanType fan, uint8_t duty) {
    m_manualControl = true;
    return m_ec.setFanDuty(fan, duty);
}

Result FanProfileManager::disableManualControl() {
    m_manualControl = false;
    // Re-apply current profile
    if (!m_currentProfile.empty()) {
        return applyProfile(m_currentProfile);
    }
    return {ErrorCode::Success, ""};
}

bool FanProfileManager::isManualControlActive() const {
    return m_manualControl;
}

Result FanProfileManager::parseProfileJson(const std::filesystem::path& file, FanCurve& curve) {
    std::ifstream ifs(file);
    if (!ifs) {
        return {ErrorCode::ConfigLoadError, "Could not open profile file"};
    }
    
    std::stringstream buffer;
    buffer << ifs.rdbuf();
    std::string content = buffer.str();
    
    // Basic JSON parsing - extract name
    auto namePos = content.find("\"Name\"");
    if (namePos != std::string::npos) {
        auto start = content.find("\"", namePos + 6) + 1;
        auto end = content.find("\"", start);
        curve.name = content.substr(start, end - start);
    } else {
        curve.name = file.stem().string();
    }
    
    // Parse CPU curve
    auto cpuPos = content.find("\"CPU\"");
    if (cpuPos != std::string::npos) {
        auto arrayStart = content.find("[", cpuPos);
        auto arrayEnd = content.find("]", arrayStart);
        if (arrayStart != std::string::npos && arrayEnd != std::string::npos) {
            std::string cpuArray = content.substr(arrayStart, arrayEnd - arrayStart + 1);
            
            // Parse each point
            size_t pos = 0;
            while ((pos = cpuArray.find("{", pos)) != std::string::npos) {
                auto pointEnd = cpuArray.find("}", pos);
                std::string point = cpuArray.substr(pos, pointEnd - pos + 1);
                
                FanCurvePoint p;
                
                // Extract values
                auto extractInt = [&point](const std::string& key) -> int {
                    auto keyPos = point.find(key);
                    if (keyPos == std::string::npos) return 0;
                    auto colonPos = point.find(":", keyPos);
                    auto commaPos = point.find_first_of(",}", colonPos);
                    std::string val = point.substr(colonPos + 1, commaPos - colonPos - 1);
                    // Trim whitespace
                    val.erase(0, val.find_first_not_of(" \t"));
                    val.erase(val.find_last_not_of(" \t") + 1);
                    return std::stoi(val);
                };
                
                p.id = extractInt("\"ID\"");
                p.up_temp = extractInt("\"UpT\"");
                p.down_temp = extractInt("\"DownT\"");
                p.duty = extractInt("\"Duty\"");
                
                curve.cpu_curve.push_back(p);
                pos = pointEnd + 1;
            }
        }
    }
    
    // Parse GPU curve (same logic)
    auto gpuPos = content.find("\"GPU\"");
    if (gpuPos != std::string::npos) {
        auto arrayStart = content.find("[", gpuPos);
        auto arrayEnd = content.find("]", arrayStart);
        if (arrayStart != std::string::npos && arrayEnd != std::string::npos) {
            std::string gpuArray = content.substr(arrayStart, arrayEnd - arrayStart + 1);
            
            size_t pos = 0;
            while ((pos = gpuArray.find("{", pos)) != std::string::npos) {
                auto pointEnd = gpuArray.find("}", pos);
                std::string point = gpuArray.substr(pos, pointEnd - pos + 1);
                
                FanCurvePoint p;
                
                auto extractInt = [&point](const std::string& key) -> int {
                    auto keyPos = point.find(key);
                    if (keyPos == std::string::npos) return 0;
                    auto colonPos = point.find(":", keyPos);
                    auto commaPos = point.find_first_of(",}", colonPos);
                    std::string val = point.substr(colonPos + 1, commaPos - colonPos - 1);
                    val.erase(0, val.find_first_not_of(" \t"));
                    val.erase(val.find_last_not_of(" \t") + 1);
                    return std::stoi(val);
                };
                
                p.id = extractInt("\"ID\"");
                p.up_temp = extractInt("\"UpT\"");
                p.down_temp = extractInt("\"DownT\"");
                p.duty = extractInt("\"Duty\"");
                
                curve.gpu_curve.push_back(p);
                pos = pointEnd + 1;
            }
        }
    }
    
    curve.activated = true;
    return {ErrorCode::Success, ""};
}

// ============================================================================
// FanCurveInterpolator Implementation
// ============================================================================

FanCurveInterpolator::FanCurveInterpolator(const std::vector<FanCurvePoint>& curve)
    : m_curve(curve) {
    // Sort by temperature
    std::sort(m_curve.begin(), m_curve.end(),
        [](const FanCurvePoint& a, const FanCurvePoint& b) {
            return a.up_temp < b.up_temp;
        });
}

uint8_t FanCurveInterpolator::getDutyForTemp(int temperature) const {
    if (m_curve.empty()) {
        return 0;
    }
    
    // Find the appropriate point
    for (size_t i = 0; i < m_curve.size(); i++) {
        if (temperature < m_curve[i].up_temp) {
            if (i == 0) {
                return m_curve[0].duty;
            }
            // Linear interpolation between points
            const auto& prev = m_curve[i - 1];
            const auto& curr = m_curve[i];
            
            float ratio = static_cast<float>(temperature - prev.up_temp) / 
                          static_cast<float>(curr.up_temp - prev.up_temp);
            
            return prev.duty + ratio * (curr.duty - prev.duty);
        }
    }
    
    return m_curve.back().duty;
}

uint8_t FanCurveInterpolator::getDutyWithHysteresis(int temperature, 
                                                     uint8_t currentDuty,
                                                     bool tempRising) const {
    if (m_curve.empty()) {
        return currentDuty;
    }
    
    for (const auto& point : m_curve) {
        if (tempRising) {
            // Use up_temp threshold when heating up
            if (temperature >= point.up_temp && point.duty > currentDuty) {
                return point.duty;
            }
        } else {
            // Use down_temp threshold when cooling down
            if (temperature <= point.down_temp && point.duty < currentDuty) {
                return point.duty;
            }
        }
    }
    
    return currentDuty;
}

// ============================================================================
// FanDaemon Implementation
// ============================================================================

FanDaemon::FanDaemon(ECController& ec, FanProfileManager& profiles)
    : m_ec(ec), m_profiles(profiles) {
}

FanDaemon::~FanDaemon() {
    stop();
}

Result FanDaemon::start() {
    if (m_running) {
        return {ErrorCode::Success, "Already running"};
    }
    
    m_running = true;
    std::thread([this]() { controlLoop(); }).detach();
    
    return {ErrorCode::Success, "Fan daemon started"};
}

void FanDaemon::stop() {
    m_running = false;
}

bool FanDaemon::isRunning() const {
    return m_running;
}

void FanDaemon::setUpdateInterval(uint32_t ms) {
    m_updateInterval = ms;
}

void FanDaemon::setCpuTempAlert(int temp) {
    m_cpuTempAlert = temp;
}

void FanDaemon::setGpuTempAlert(int temp) {
    m_gpuTempAlert = temp;
}

void FanDaemon::setTempAlertCallback(TempAlertCallback callback) {
    m_alertCallback = callback;
}

void FanDaemon::controlLoop() {
    while (m_running) {
        // Skip if manual control is active
        if (m_profiles.isManualControlActive()) {
            std::this_thread::sleep_for(std::chrono::milliseconds(m_updateInterval));
            continue;
        }
        
        // Get current profile
        auto profileOpt = m_profiles.getProfile(m_profiles.getCurrentProfile());
        if (!profileOpt) {
            std::this_thread::sleep_for(std::chrono::milliseconds(m_updateInterval));
            continue;
        }
        
        const auto& profile = *profileOpt;
        
        // Get temperatures
        auto temps = m_ec.getTemperatures();
        
        // Check for alerts
        if (m_alertCallback) {
            if (temps.cpu_temp >= m_cpuTempAlert) {
                m_alertCallback(FanType::CPU, temps.cpu_temp);
            }
            if (temps.gpu_temp >= m_gpuTempAlert) {
                m_alertCallback(FanType::GPU, temps.gpu_temp);
            }
        }
        
        // Calculate target fan speeds
        FanCurveInterpolator cpuInterp(profile.cpu_curve);
        FanCurveInterpolator gpuInterp(profile.gpu_curve);
        
        auto speeds = m_ec.getFanSpeeds();
        
        bool cpuRising = temps.cpu_temp > m_lastCpuTemp;
        bool gpuRising = temps.gpu_temp > m_lastGpuTemp;
        
        uint8_t cpuDuty = cpuInterp.getDutyWithHysteresis(
            temps.cpu_temp, speeds.cpu_duty, cpuRising);
        uint8_t gpuDuty = gpuInterp.getDutyWithHysteresis(
            temps.gpu_temp, speeds.gpu_duty, gpuRising);
        
        // Apply fan speeds
        m_ec.setFanDuty(FanType::CPU, cpuDuty);
        m_ec.setFanDuty(FanType::GPU, gpuDuty);
        
        // Store temperatures for next iteration
        m_lastCpuTemp = temps.cpu_temp;
        m_lastGpuTemp = temps.gpu_temp;
        
        std::this_thread::sleep_for(std::chrono::milliseconds(m_updateInterval));
    }
}

} // namespace revolt
