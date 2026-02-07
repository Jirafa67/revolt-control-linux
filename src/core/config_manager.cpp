#include "revolt/config_manager.hpp"
#include <fstream>
#include <sstream>
#include <cstdlib>
#include <pwd.h>
#include <unistd.h>

namespace revolt {

ConfigManager::ConfigManager() = default;
ConfigManager::~ConfigManager() = default;

Result ConfigManager::initialize() {
    // Determine config paths
    const char* home = getenv("HOME");
    if (!home) {
        struct passwd* pw = getpwuid(getuid());
        if (pw) {
            home = pw->pw_dir;
        }
    }
    
    if (!home) {
        return {ErrorCode::ConfigLoadError, "Could not determine home directory"};
    }
    
    m_paths.configDir = std::filesystem::path(home) / ".config" / "revolt-control";
    m_paths.profilesDir = m_paths.configDir / "profiles";
    m_paths.mainConfig = m_paths.configDir / "config.json";
    m_paths.systemProfiles = "/usr/share/revolt-control/profiles";
    
    // Create directories if needed
    auto result = ensureDirectories();
    if (!result.ok()) {
        return result;
    }
    
    // Load settings
    loadSettings();
    
    return {ErrorCode::Success, "Configuration initialized"};
}

Result ConfigManager::ensureDirectories() {
    try {
        std::filesystem::create_directories(m_paths.configDir);
        std::filesystem::create_directories(m_paths.profilesDir);
    } catch (const std::exception& e) {
        return {ErrorCode::ConfigSaveError, 
                std::string("Could not create config directories: ") + e.what()};
    }
    
    return {ErrorCode::Success, ""};
}

Result ConfigManager::loadSettings() {
    if (!std::filesystem::exists(m_paths.mainConfig)) {
        // Create default settings
        return saveSettings();
    }
    
    std::ifstream file(m_paths.mainConfig);
    if (!file) {
        return {ErrorCode::ConfigLoadError, "Could not open config file"};
    }
    
    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string content = buffer.str();
    
    // Parse JSON (simplified - use proper JSON library in production)
    auto extractBool = [&content](const std::string& key, bool defaultVal) -> bool {
        auto pos = content.find("\"" + key + "\"");
        if (pos == std::string::npos) return defaultVal;
        auto colonPos = content.find(":", pos);
        auto valueStart = content.find_first_not_of(" \t\n", colonPos + 1);
        return content.substr(valueStart, 4) == "true";
    };
    
    auto extractInt = [&content](const std::string& key, int defaultVal) -> int {
        auto pos = content.find("\"" + key + "\"");
        if (pos == std::string::npos) return defaultVal;
        auto colonPos = content.find(":", pos);
        auto valueStart = content.find_first_of("0123456789-", colonPos);
        auto valueEnd = content.find_first_not_of("0123456789-", valueStart);
        try {
            return std::stoi(content.substr(valueStart, valueEnd - valueStart));
        } catch (...) {
            return defaultVal;
        }
    };
    
    auto extractString = [&content](const std::string& key, 
                                     const std::string& defaultVal) -> std::string {
        auto pos = content.find("\"" + key + "\"");
        if (pos == std::string::npos) return defaultVal;
        auto colonPos = content.find(":", pos);
        auto quoteStart = content.find("\"", colonPos);
        auto quoteEnd = content.find("\"", quoteStart + 1);
        return content.substr(quoteStart + 1, quoteEnd - quoteStart - 1);
    };
    
    m_settings.startMinimized = extractBool("startMinimized", false);
    m_settings.startWithSystem = extractBool("startWithSystem", true);
    m_settings.showTrayIcon = extractBool("showTrayIcon", true);
    m_settings.language = extractString("language", "en-us");
    m_settings.theme = extractString("theme", "dark");
    m_settings.autoFanControl = extractBool("autoFanControl", true);
    m_settings.fanUpdateInterval = extractInt("fanUpdateInterval", 1000);
    m_settings.rememberKeyboardState = extractBool("rememberKeyboardState", true);
    m_settings.keyboardOffOnSleep = extractBool("keyboardOffOnSleep", true);
    m_settings.keyboardIdleTimeout = extractInt("keyboardIdleTimeout", 10);
    m_settings.cpuTempAlert = extractInt("cpuTempAlert", 95);
    m_settings.gpuTempAlert = extractInt("gpuTempAlert", 90);
    m_settings.showTempNotifications = extractBool("showTempNotifications", true);
    m_settings.switchModeOnAC = extractBool("switchModeOnAC", true);
    
    return {ErrorCode::Success, "Settings loaded"};
}

Result ConfigManager::saveSettings() {
    std::ofstream file(m_paths.mainConfig);
    if (!file) {
        return {ErrorCode::ConfigSaveError, "Could not open config file for writing"};
    }
    
    file << "{\n";
    file << "  \"startMinimized\": " << (m_settings.startMinimized ? "true" : "false") << ",\n";
    file << "  \"startWithSystem\": " << (m_settings.startWithSystem ? "true" : "false") << ",\n";
    file << "  \"showTrayIcon\": " << (m_settings.showTrayIcon ? "true" : "false") << ",\n";
    file << "  \"language\": \"" << m_settings.language << "\",\n";
    file << "  \"theme\": \"" << m_settings.theme << "\",\n";
    file << "  \"autoFanControl\": " << (m_settings.autoFanControl ? "true" : "false") << ",\n";
    file << "  \"fanUpdateInterval\": " << m_settings.fanUpdateInterval << ",\n";
    file << "  \"rememberKeyboardState\": " << (m_settings.rememberKeyboardState ? "true" : "false") << ",\n";
    file << "  \"keyboardOffOnSleep\": " << (m_settings.keyboardOffOnSleep ? "true" : "false") << ",\n";
    file << "  \"keyboardIdleTimeout\": " << (int)m_settings.keyboardIdleTimeout << ",\n";
    file << "  \"cpuTempAlert\": " << m_settings.cpuTempAlert << ",\n";
    file << "  \"gpuTempAlert\": " << m_settings.gpuTempAlert << ",\n";
    file << "  \"showTempNotifications\": " << (m_settings.showTempNotifications ? "true" : "false") << ",\n";
    file << "  \"switchModeOnAC\": " << (m_settings.switchModeOnAC ? "true" : "false") << "\n";
    file << "}\n";
    
    return {ErrorCode::Success, "Settings saved"};
}

Result ConfigManager::loadFanProfiles() {
    m_fanProfiles.clear();
    
    // Load from user profiles directory
    if (std::filesystem::exists(m_paths.profilesDir)) {
        for (const auto& entry : std::filesystem::directory_iterator(m_paths.profilesDir)) {
            if (entry.path().extension() == ".json") {
                // Parse profile (simplified)
                std::ifstream file(entry.path());
                if (file) {
                    std::stringstream buffer;
                    buffer << file.rdbuf();
                    FanCurve curve = parseWindowsFanCurve(buffer.str());
                    if (curve.name.empty()) {
                        curve.name = entry.path().stem().string();
                    }
                    m_fanProfiles.push_back(curve);
                }
            }
        }
    }
    
    // Load from system profiles as fallback
    if (std::filesystem::exists(m_paths.systemProfiles)) {
        for (const auto& entry : std::filesystem::directory_iterator(m_paths.systemProfiles)) {
            if (entry.path().extension() == ".json") {
                std::ifstream file(entry.path());
                if (file) {
                    std::stringstream buffer;
                    buffer << file.rdbuf();
                    FanCurve curve = parseWindowsFanCurve(buffer.str());
                    if (curve.name.empty()) {
                        curve.name = entry.path().stem().string();
                    }
                    
                    // Only add if not already present
                    bool exists = false;
                    for (const auto& existing : m_fanProfiles) {
                        if (existing.name == curve.name) {
                            exists = true;
                            break;
                        }
                    }
                    
                    if (!exists) {
                        m_fanProfiles.push_back(curve);
                    }
                }
            }
        }
    }
    
    return {ErrorCode::Success, 
            "Loaded " + std::to_string(m_fanProfiles.size()) + " fan profiles"};
}

std::vector<FanCurve> ConfigManager::getFanProfiles() const {
    return m_fanProfiles;
}

std::optional<FanCurve> ConfigManager::getFanProfile(const std::string& name) const {
    for (const auto& profile : m_fanProfiles) {
        if (profile.name == name) {
            return profile;
        }
    }
    return std::nullopt;
}

Result ConfigManager::saveFanProfile(const FanCurve& profile) {
    auto path = m_paths.profilesDir / (profile.name + ".json");
    
    std::ofstream file(path);
    if (!file) {
        return {ErrorCode::ConfigSaveError, "Could not create profile file"};
    }
    
    file << "{\n";
    file << "  \"Activated\": " << (profile.activated ? "true" : "false") << ",\n";
    file << "  \"Name\": \"" << profile.name << "\",\n";
    
    file << "  \"CPU\": [\n";
    for (size_t i = 0; i < profile.cpu_curve.size(); i++) {
        const auto& p = profile.cpu_curve[i];
        file << "    {\"ID\": " << (int)p.id 
             << ", \"UpT\": " << (int)p.up_temp 
             << ", \"DownT\": " << (int)p.down_temp 
             << ", \"Duty\": " << (int)p.duty << "}";
        if (i < profile.cpu_curve.size() - 1) file << ",";
        file << "\n";
    }
    file << "  ],\n";
    
    file << "  \"GPU\": [\n";
    for (size_t i = 0; i < profile.gpu_curve.size(); i++) {
        const auto& p = profile.gpu_curve[i];
        file << "    {\"ID\": " << (int)p.id 
             << ", \"UpT\": " << (int)p.up_temp 
             << ", \"DownT\": " << (int)p.down_temp 
             << ", \"Duty\": " << (int)p.duty << "}";
        if (i < profile.gpu_curve.size() - 1) file << ",";
        file << "\n";
    }
    file << "  ]\n";
    
    file << "}\n";
    
    return {ErrorCode::Success, "Profile saved"};
}

Result ConfigManager::deleteFanProfile(const std::string& name) {
    auto path = m_paths.profilesDir / (name + ".json");
    
    if (std::filesystem::exists(path)) {
        std::filesystem::remove(path);
    }
    
    m_fanProfiles.erase(
        std::remove_if(m_fanProfiles.begin(), m_fanProfiles.end(),
            [&name](const FanCurve& c) { return c.name == name; }),
        m_fanProfiles.end()
    );
    
    return {ErrorCode::Success, "Profile deleted"};
}

FanCurve ConfigManager::parseWindowsFanCurve(const std::string& json) {
    FanCurve curve;
    
    // This parser handles the Windows app JSON format
    // Very simplified - production code should use nlohmann/json
    
    auto extractInt = [&json](size_t start, const std::string& key) -> int {
        auto pos = json.find(key, start);
        if (pos == std::string::npos) return 0;
        auto colonPos = json.find(":", pos);
        auto valueStart = json.find_first_of("0123456789-", colonPos);
        auto valueEnd = json.find_first_not_of("0123456789-", valueStart);
        try {
            return std::stoi(json.substr(valueStart, valueEnd - valueStart));
        } catch (...) {
            return 0;
        }
    };
    
    // Parse CPU curve
    auto cpuPos = json.find("\"CPU\"");
    if (cpuPos != std::string::npos) {
        size_t searchPos = cpuPos;
        while ((searchPos = json.find("{", searchPos + 1)) != std::string::npos) {
            auto endPos = json.find("}", searchPos);
            if (endPos == std::string::npos) break;
            if (json.find("\"GPU\"", cpuPos) != std::string::npos && 
                searchPos > json.find("\"GPU\"", cpuPos)) break;
            
            FanCurvePoint p;
            p.id = extractInt(searchPos, "\"ID\"");
            p.up_temp = extractInt(searchPos, "\"UpT\"");
            p.down_temp = extractInt(searchPos, "\"DownT\"");
            p.duty = extractInt(searchPos, "\"Duty\"");
            
            curve.cpu_curve.push_back(p);
            searchPos = endPos;
        }
    }
    
    // Parse GPU curve
    auto gpuPos = json.find("\"GPU\"");
    if (gpuPos != std::string::npos) {
        size_t searchPos = gpuPos;
        while ((searchPos = json.find("{", searchPos + 1)) != std::string::npos) {
            auto endPos = json.find("}", searchPos);
            if (endPos == std::string::npos) break;
            
            FanCurvePoint p;
            p.id = extractInt(searchPos, "\"ID\"");
            p.up_temp = extractInt(searchPos, "\"UpT\"");
            p.down_temp = extractInt(searchPos, "\"DownT\"");
            p.duty = extractInt(searchPos, "\"Duty\"");
            
            curve.gpu_curve.push_back(p);
            searchPos = endPos;
        }
    }
    
    // Extract name
    auto namePos = json.find("\"Name\"");
    if (namePos != std::string::npos) {
        auto quoteStart = json.find("\"", namePos + 6) + 1;
        auto quoteEnd = json.find("\"", quoteStart);
        curve.name = json.substr(quoteStart, quoteEnd - quoteStart);
    }
    
    curve.activated = true;
    return curve;
}

} // namespace revolt
