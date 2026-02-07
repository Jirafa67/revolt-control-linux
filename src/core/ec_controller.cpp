#include "revolt/ec_controller.hpp"
#include <fstream>
#include <cstring>
#include <unistd.h>
#include <fcntl.h>
#include <sys/io.h>
#include <chrono>
#include <thread>

namespace revolt {

// ============================================================================
// ECController Implementation
// ============================================================================

class ECController::Impl {
public:
    // EC Register map for Clevo/Tongfang laptops
    // These registers need verification on actual hardware
    
    // System registers
    static constexpr uint8_t REG_EC_VERSION = 0x00;
    static constexpr uint8_t REG_MODEL_ID = 0x02;
    
    // Temperature registers
    static constexpr uint8_t REG_CPU_TEMP = 0x07;
    static constexpr uint8_t REG_GPU_TEMP = 0x08;
    static constexpr uint8_t REG_AMBIENT_TEMP = 0x09;
    
    // Fan registers
    static constexpr uint8_t REG_CPU_FAN_DUTY = 0x10;
    static constexpr uint8_t REG_GPU_FAN_DUTY = 0x11;
    static constexpr uint8_t REG_CPU_FAN_RPM_L = 0x12;
    static constexpr uint8_t REG_CPU_FAN_RPM_H = 0x13;
    static constexpr uint8_t REG_GPU_FAN_RPM_L = 0x14;
    static constexpr uint8_t REG_GPU_FAN_RPM_H = 0x15;
    static constexpr uint8_t REG_FAN_BOOST = 0x16;
    static constexpr uint8_t REG_FAN_MODE = 0x17;
    
    // Performance mode register
    static constexpr uint8_t REG_PERF_MODE = 0x20;
    
    // Power registers
    static constexpr uint8_t REG_PL1 = 0x30;
    static constexpr uint8_t REG_PL2 = 0x32;
    static constexpr uint8_t REG_TCC_OFFSET = 0x34;
    
    // Battery registers
    static constexpr uint8_t REG_BAT_STATUS = 0x50;
    static constexpr uint8_t REG_BAT_PERCENT = 0x51;
    static constexpr uint8_t REG_BAT_HEALTH = 0x52;
    static constexpr uint8_t REG_BAT_PROTECTION = 0x53;
    
    // dGPU registers
    static constexpr uint8_t REG_DGPU_STATUS = 0x60;
    static constexpr uint8_t REG_DGPU_CONTROL = 0x61;
};

ECController::ECController() : pImpl(std::make_unique<Impl>()) {
}

ECController::~ECController() {
    shutdown();
}

Result ECController::initialize() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_initialized) {
        return {ErrorCode::Success, "Already initialized"};
    }
    
    // Try to create a driver if not set
    if (!m_driver) {
        // First try Clevo EC driver
        auto clevoDriver = std::make_unique<ClevoECDriver>();
        auto result = clevoDriver->initialize();
        
        if (result.ok()) {
            m_driver = std::move(clevoDriver);
        } else {
            // Try ACPI call as fallback
            auto acpiDriver = std::make_unique<ACPICallDriver>();
            result = acpiDriver->initialize();
            
            if (result.ok()) {
                m_driver = std::move(acpiDriver);
            } else {
                return {ErrorCode::DriverNotLoaded, 
                        "Could not initialize any EC driver. "
                        "Make sure ec_sys module is loaded with write_support=1"};
            }
        }
    }
    
    // Detect hardware
    m_hwInfo = detectHardware();
    
    if (!isHardwareSupported()) {
        return {ErrorCode::HardwareNotSupported, 
                "Hardware model not recognized: " + m_hwInfo.model_code};
    }
    
    m_initialized = true;
    return {ErrorCode::Success, "EC Controller initialized"};
}

void ECController::shutdown() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (m_driver) {
        m_driver->shutdown();
    }
    m_initialized = false;
}

bool ECController::isInitialized() const {
    return m_initialized;
}

HardwareInfo ECController::detectHardware() {
    HardwareInfo info;
    
    if (!m_driver || !m_driver->isInitialized()) {
        return info;
    }
    
    // Read model ID from EC
    uint8_t modelBytes[4];
    if (m_driver->readBytes(Impl::REG_MODEL_ID, modelBytes, 4).ok()) {
        // Convert to model string (format varies by manufacturer)
        info.model_code = std::string(reinterpret_cast<char*>(modelBytes), 4);
    }
    
    // Check for dGPU
    uint8_t dgpuStatus;
    if (m_driver->readByte(Impl::REG_DGPU_STATUS, dgpuStatus).ok()) {
        info.has_dgpu = (dgpuStatus != 0xFF);
    }
    
    // Assume 4-zone RGB keyboard for supported models
    info.has_rgb_keyboard = true;
    info.keyboard_zones = 4;
    info.has_lightbar = true;
    
    return info;
}

bool ECController::isHardwareSupported() {
    // List of known supported model prefixes
    static const std::vector<std::string> supportedModels = {
        "PH4A", "PH4T", "PH6A", "PH6T"  // PcCom Revolt / Clevo models
    };
    
    for (const auto& prefix : supportedModels) {
        if (m_hwInfo.model_code.find(prefix) == 0) {
            return true;
        }
    }
    
    // Allow unknown hardware in debug mode
    #ifdef DEBUG_MODE
    return true;
    #endif
    
    return false;
}

Result ECController::setPerformanceMode(PerformanceMode mode) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    return m_driver->writeByte(Impl::REG_PERF_MODE, static_cast<uint8_t>(mode));
}

PerformanceMode ECController::getPerformanceMode() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return PerformanceMode::Office;
    }
    
    uint8_t mode;
    if (m_driver->readByte(Impl::REG_PERF_MODE, mode).ok()) {
        return static_cast<PerformanceMode>(mode);
    }
    
    return PerformanceMode::Office;
}

Result ECController::setFanDuty(FanType fan, uint8_t duty) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    // Clamp duty to 0-100
    duty = std::min(duty, static_cast<uint8_t>(100));
    
    uint8_t reg = (fan == FanType::CPU) ? 
                   Impl::REG_CPU_FAN_DUTY : Impl::REG_GPU_FAN_DUTY;
    
    return m_driver->writeByte(reg, duty);
}

Result ECController::setFanCurve(const FanCurve& curve) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    // Fan curves are typically stored in EC RAM
    // The exact implementation depends on the specific EC firmware
    // This is a simplified version - real implementation would write
    // the curve points to appropriate EC registers
    
    // For now, we'll just apply the curve in software
    // The FanDaemon class handles this
    
    return {ErrorCode::Success, "Fan curve set"};
}

FanSpeeds ECController::getFanSpeeds() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    FanSpeeds speeds;
    
    if (!m_initialized) {
        return speeds;
    }
    
    uint8_t rpmL, rpmH;
    
    // CPU fan RPM
    if (m_driver->readByte(Impl::REG_CPU_FAN_RPM_L, rpmL).ok() &&
        m_driver->readByte(Impl::REG_CPU_FAN_RPM_H, rpmH).ok()) {
        speeds.cpu_rpm = (rpmH << 8) | rpmL;
    }
    
    // GPU fan RPM
    if (m_driver->readByte(Impl::REG_GPU_FAN_RPM_L, rpmL).ok() &&
        m_driver->readByte(Impl::REG_GPU_FAN_RPM_H, rpmH).ok()) {
        speeds.gpu_rpm = (rpmH << 8) | rpmL;
    }
    
    // Duty cycles
    uint8_t duty;
    if (m_driver->readByte(Impl::REG_CPU_FAN_DUTY, duty).ok()) {
        speeds.cpu_duty = duty;
    }
    if (m_driver->readByte(Impl::REG_GPU_FAN_DUTY, duty).ok()) {
        speeds.gpu_duty = duty;
    }
    
    return speeds;
}

Result ECController::enableFanBoost(bool enable) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    return m_driver->writeByte(Impl::REG_FAN_BOOST, enable ? 1 : 0);
}

SystemTemperatures ECController::getTemperatures() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    SystemTemperatures temps;
    
    if (!m_initialized) {
        return temps;
    }
    
    uint8_t temp;
    
    if (m_driver->readByte(Impl::REG_CPU_TEMP, temp).ok()) {
        temps.cpu_temp = temp;
    }
    
    if (m_driver->readByte(Impl::REG_GPU_TEMP, temp).ok()) {
        temps.gpu_temp = temp;
    }
    
    if (m_driver->readByte(Impl::REG_AMBIENT_TEMP, temp).ok()) {
        temps.ambient_temp = temp;
    }
    
    return temps;
}

Result ECController::setPowerLimits(uint32_t pl1, uint32_t pl2) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    // PL values are typically in watts, stored as 16-bit values
    auto result = m_driver->writeByte(Impl::REG_PL1, pl1 & 0xFF);
    if (!result.ok()) return result;
    
    result = m_driver->writeByte(Impl::REG_PL1 + 1, (pl1 >> 8) & 0xFF);
    if (!result.ok()) return result;
    
    result = m_driver->writeByte(Impl::REG_PL2, pl2 & 0xFF);
    if (!result.ok()) return result;
    
    return m_driver->writeByte(Impl::REG_PL2 + 1, (pl2 >> 8) & 0xFF);
}

Result ECController::setTCCOffset(int8_t offset) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    return m_driver->writeByte(Impl::REG_TCC_OFFSET, static_cast<uint8_t>(offset));
}

PowerConfig ECController::getPowerConfig() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    PowerConfig config;
    
    if (!m_initialized) {
        return config;
    }
    
    uint8_t low, high;
    
    if (m_driver->readByte(Impl::REG_PL1, low).ok() &&
        m_driver->readByte(Impl::REG_PL1 + 1, high).ok()) {
        config.pl1 = (high << 8) | low;
    }
    
    if (m_driver->readByte(Impl::REG_PL2, low).ok() &&
        m_driver->readByte(Impl::REG_PL2 + 1, high).ok()) {
        config.pl2 = (high << 8) | low;
    }
    
    uint8_t tcc;
    if (m_driver->readByte(Impl::REG_TCC_OFFSET, tcc).ok()) {
        config.tcc_offset = static_cast<int8_t>(tcc);
    }
    
    return config;
}

BatteryStatus ECController::getBatteryStatus() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    BatteryStatus status;
    
    if (!m_initialized) {
        return status;
    }
    
    uint8_t val;
    
    if (m_driver->readByte(Impl::REG_BAT_STATUS, val).ok()) {
        status.charging = (val & 0x01) != 0;
        status.ac_connected = (val & 0x02) != 0;
    }
    
    if (m_driver->readByte(Impl::REG_BAT_PERCENT, val).ok()) {
        status.percentage = val;
    }
    
    if (m_driver->readByte(Impl::REG_BAT_HEALTH, val).ok()) {
        status.health_percent = val;
    }
    
    if (m_driver->readByte(Impl::REG_BAT_PROTECTION, val).ok()) {
        status.protection_mode = static_cast<BatteryStatus::ProtectionMode>(val);
    }
    
    return status;
}

Result ECController::setBatteryProtectionMode(BatteryStatus::ProtectionMode mode) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    return m_driver->writeByte(Impl::REG_BAT_PROTECTION, static_cast<uint8_t>(mode));
}

bool ECController::isDGPUActive() {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized || !m_hwInfo.has_dgpu) {
        return false;
    }
    
    uint8_t status;
    if (m_driver->readByte(Impl::REG_DGPU_STATUS, status).ok()) {
        return (status & 0x01) != 0;
    }
    
    return false;
}

Result ECController::setDGPUEnabled(bool enabled) {
    std::lock_guard<std::mutex> lock(m_mutex);
    
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "EC not initialized"};
    }
    
    if (!m_hwInfo.has_dgpu) {
        return {ErrorCode::HardwareNotSupported, "No discrete GPU detected"};
    }
    
    return m_driver->writeByte(Impl::REG_DGPU_CONTROL, enabled ? 1 : 0);
}

SystemStatus ECController::getSystemStatus() {
    SystemStatus status;
    
    status.current_mode = getPerformanceMode();
    status.temps = getTemperatures();
    status.fans = getFanSpeeds();
    status.battery = getBatteryStatus();
    status.power = getPowerConfig();
    status.dgpu_active = isDGPUActive();
    
    return status;
}

void ECController::setDriver(std::unique_ptr<IECDriver> driver) {
    std::lock_guard<std::mutex> lock(m_mutex);
    m_driver = std::move(driver);
}

// ============================================================================
// ClevoECDriver Implementation
// ============================================================================

ClevoECDriver::ClevoECDriver() = default;

ClevoECDriver::~ClevoECDriver() {
    shutdown();
}

Result ClevoECDriver::initialize() {
    // Try sysfs first
    auto result = openECSysFS();
    if (result.ok()) {
        m_initialized = true;
        m_useDirectIO = false;
        return result;
    }
    
    // Fall back to direct I/O
    result = openDirectIO();
    if (result.ok()) {
        m_initialized = true;
        m_useDirectIO = true;
        return result;
    }
    
    return {ErrorCode::DriverNotLoaded, 
            "Could not access EC via sysfs or direct I/O"};
}

void ClevoECDriver::shutdown() {
    if (m_ecFd >= 0) {
        close(m_ecFd);
        m_ecFd = -1;
    }
    
    if (m_useDirectIO) {
        ioperm(EC_DATA_PORT, 1, 0);
        ioperm(EC_CMD_PORT, 1, 0);
    }
    
    m_initialized = false;
}

bool ClevoECDriver::isInitialized() const {
    return m_initialized;
}

Result ClevoECDriver::openECSysFS() {
    // Try debugfs path
    m_ecFd = open("/sys/kernel/debug/ec/ec0/io", O_RDWR);
    if (m_ecFd >= 0) {
        return {ErrorCode::Success, "Opened EC via debugfs"};
    }
    
    // Try alternative paths
    const char* paths[] = {
        "/dev/ec",
        "/sys/devices/platform/clevo-wmi/ec"
    };
    
    for (const auto& path : paths) {
        m_ecFd = open(path, O_RDWR);
        if (m_ecFd >= 0) {
            return {ErrorCode::Success, std::string("Opened EC via ") + path};
        }
    }
    
    return {ErrorCode::ECAccessDenied, 
            "Could not open EC device. Try: sudo modprobe ec_sys write_support=1"};
}

Result ClevoECDriver::openDirectIO() {
    // Request I/O port access (requires root)
    if (ioperm(EC_DATA_PORT, 1, 1) != 0) {
        return {ErrorCode::ECAccessDenied, 
                "Could not get I/O port permission for EC data port"};
    }
    
    if (ioperm(EC_CMD_PORT, 1, 1) != 0) {
        ioperm(EC_DATA_PORT, 1, 0);
        return {ErrorCode::ECAccessDenied, 
                "Could not get I/O port permission for EC command port"};
    }
    
    return {ErrorCode::Success, "Opened EC via direct I/O"};
}

Result ClevoECDriver::readByte(uint8_t reg, uint8_t& value) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Driver not initialized"};
    }
    
    if (!m_useDirectIO) {
        // SysFS method
        if (lseek(m_ecFd, reg, SEEK_SET) < 0) {
            return {ErrorCode::ECReadError, "Failed to seek EC register"};
        }
        
        if (read(m_ecFd, &value, 1) != 1) {
            return {ErrorCode::ECReadError, "Failed to read EC register"};
        }
    } else {
        // Direct I/O method
        // Wait for IBF to clear
        int timeout = 1000;
        while ((inb(EC_CMD_PORT) & 0x02) && timeout--) {
            usleep(10);
        }
        if (timeout <= 0) {
            return {ErrorCode::ECReadError, "EC IBF timeout"};
        }
        
        // Send read command
        outb(EC_CMD_READ, EC_CMD_PORT);
        
        // Wait for IBF
        timeout = 1000;
        while ((inb(EC_CMD_PORT) & 0x02) && timeout--) {
            usleep(10);
        }
        if (timeout <= 0) {
            return {ErrorCode::ECReadError, "EC IBF timeout after command"};
        }
        
        // Send register address
        outb(reg, EC_DATA_PORT);
        
        // Wait for OBF
        timeout = 1000;
        while (!(inb(EC_CMD_PORT) & 0x01) && timeout--) {
            usleep(10);
        }
        if (timeout <= 0) {
            return {ErrorCode::ECReadError, "EC OBF timeout"};
        }
        
        // Read value
        value = inb(EC_DATA_PORT);
    }
    
    return {ErrorCode::Success, ""};
}

Result ClevoECDriver::writeByte(uint8_t reg, uint8_t value) {
    if (!m_initialized) {
        return {ErrorCode::ECAccessDenied, "Driver not initialized"};
    }
    
    if (!m_useDirectIO) {
        // SysFS method
        if (lseek(m_ecFd, reg, SEEK_SET) < 0) {
            return {ErrorCode::ECWriteError, "Failed to seek EC register"};
        }
        
        if (write(m_ecFd, &value, 1) != 1) {
            return {ErrorCode::ECWriteError, "Failed to write EC register"};
        }
    } else {
        // Direct I/O method
        // Wait for IBF to clear
        int timeout = 1000;
        while ((inb(EC_CMD_PORT) & 0x02) && timeout--) {
            usleep(10);
        }
        if (timeout <= 0) {
            return {ErrorCode::ECWriteError, "EC IBF timeout"};
        }
        
        // Send write command
        outb(EC_CMD_WRITE, EC_CMD_PORT);
        
        // Wait for IBF
        timeout = 1000;
        while ((inb(EC_CMD_PORT) & 0x02) && timeout--) {
            usleep(10);
        }
        if (timeout <= 0) {
            return {ErrorCode::ECWriteError, "EC IBF timeout after command"};
        }
        
        // Send register address
        outb(reg, EC_DATA_PORT);
        
        // Wait for IBF
        timeout = 1000;
        while ((inb(EC_CMD_PORT) & 0x02) && timeout--) {
            usleep(10);
        }
        if (timeout <= 0) {
            return {ErrorCode::ECWriteError, "EC IBF timeout after address"};
        }
        
        // Write value
        outb(value, EC_DATA_PORT);
    }
    
    return {ErrorCode::Success, ""};
}

Result ClevoECDriver::readBytes(uint8_t reg, uint8_t* buffer, size_t count) {
    for (size_t i = 0; i < count; i++) {
        auto result = readByte(reg + i, buffer[i]);
        if (!result.ok()) {
            return result;
        }
    }
    return {ErrorCode::Success, ""};
}

Result ClevoECDriver::writeBytes(uint8_t reg, const uint8_t* buffer, size_t count) {
    for (size_t i = 0; i < count; i++) {
        auto result = writeByte(reg + i, buffer[i]);
        if (!result.ok()) {
            return result;
        }
    }
    return {ErrorCode::Success, ""};
}

// ============================================================================
// ACPICallDriver Implementation
// ============================================================================

ACPICallDriver::ACPICallDriver() = default;

ACPICallDriver::~ACPICallDriver() {
    shutdown();
}

Result ACPICallDriver::initialize() {
    // Try to open acpi_call interface
    m_acpiFd = open("/proc/acpi/call", O_RDWR);
    if (m_acpiFd < 0) {
        return {ErrorCode::DriverNotLoaded, 
                "Could not open /proc/acpi/call. Try: sudo modprobe acpi_call"};
    }
    
    // Detect WMI path
    // Common paths for Clevo/Tongfang laptops
    const char* wmiPaths[] = {
        "\\_SB.WMI1.WMXX",
        "\\_SB.WMID.WMXX",
        "\\_SB_.WMI1.WMXX"
    };
    
    for (const auto& path : wmiPaths) {
        m_wmiPath = path;
        uint32_t result;
        if (callWMIMethod("GetVersion", 0, result).ok()) {
            m_initialized = true;
            return {ErrorCode::Success, "ACPI call driver initialized"};
        }
    }
    
    close(m_acpiFd);
    m_acpiFd = -1;
    return {ErrorCode::HardwareNotSupported, "Could not find compatible WMI interface"};
}

void ACPICallDriver::shutdown() {
    if (m_acpiFd >= 0) {
        close(m_acpiFd);
        m_acpiFd = -1;
    }
    m_initialized = false;
}

bool ACPICallDriver::isInitialized() const {
    return m_initialized;
}

Result ACPICallDriver::callWMIMethod(const std::string& method, 
                                      uint32_t arg, 
                                      uint32_t& result) {
    if (m_acpiFd < 0) {
        return {ErrorCode::ECAccessDenied, "ACPI call not available"};
    }
    
    // Format: path.method arg
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "%s.%s 0x%08X", 
             m_wmiPath.c_str(), method.c_str(), arg);
    
    // Write command
    if (write(m_acpiFd, cmd, strlen(cmd)) < 0) {
        return {ErrorCode::ECWriteError, "Failed to write ACPI command"};
    }
    
    // Read result
    lseek(m_acpiFd, 0, SEEK_SET);
    char buffer[64];
    ssize_t len = read(m_acpiFd, buffer, sizeof(buffer) - 1);
    if (len < 0) {
        return {ErrorCode::ECReadError, "Failed to read ACPI result"};
    }
    buffer[len] = '\0';
    
    // Parse result (format: 0xXXXXXXXX)
    if (strncmp(buffer, "0x", 2) == 0) {
        result = strtoul(buffer, nullptr, 16);
        return {ErrorCode::Success, ""};
    }
    
    return {ErrorCode::ECReadError, std::string("ACPI error: ") + buffer};
}

Result ACPICallDriver::readByte(uint8_t reg, uint8_t& value) {
    uint32_t result;
    // Read command format: (reg << 8) | 0x00
    auto status = callWMIMethod("RRAM", (reg << 8), result);
    if (status.ok()) {
        value = result & 0xFF;
    }
    return status;
}

Result ACPICallDriver::writeByte(uint8_t reg, uint8_t value) {
    uint32_t result;
    // Write command format: (reg << 16) | (value << 8) | 0x01
    return callWMIMethod("WRAM", (reg << 16) | (value << 8) | 0x01, result);
}

Result ACPICallDriver::readBytes(uint8_t reg, uint8_t* buffer, size_t count) {
    for (size_t i = 0; i < count; i++) {
        auto result = readByte(reg + i, buffer[i]);
        if (!result.ok()) {
            return result;
        }
    }
    return {ErrorCode::Success, ""};
}

Result ACPICallDriver::writeBytes(uint8_t reg, const uint8_t* buffer, size_t count) {
    for (size_t i = 0; i < count; i++) {
        auto result = writeByte(reg + i, buffer[i]);
        if (!result.ok()) {
            return result;
        }
    }
    return {ErrorCode::Success, ""};
}

} // namespace revolt
