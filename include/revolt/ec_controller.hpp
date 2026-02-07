#pragma once

#include "types.hpp"
#include <memory>
#include <functional>
#include <mutex>

namespace revolt {

/**
 * Abstract interface for Embedded Controller communication
 * Different hardware may need different implementations
 */
class IECDriver {
public:
    virtual ~IECDriver() = default;
    
    virtual Result initialize() = 0;
    virtual void shutdown() = 0;
    virtual bool isInitialized() const = 0;
    
    virtual Result readByte(uint8_t reg, uint8_t& value) = 0;
    virtual Result writeByte(uint8_t reg, uint8_t value) = 0;
    virtual Result readBytes(uint8_t reg, uint8_t* buffer, size_t count) = 0;
    virtual Result writeBytes(uint8_t reg, const uint8_t* buffer, size_t count) = 0;
};

/**
 * Main EC Controller class
 * Provides high-level access to laptop hardware features
 */
class ECController {
public:
    ECController();
    ~ECController();
    
    // Initialization
    Result initialize();
    void shutdown();
    bool isInitialized() const;
    
    // Hardware detection
    HardwareInfo detectHardware();
    bool isHardwareSupported();
    
    // Performance modes
    Result setPerformanceMode(PerformanceMode mode);
    PerformanceMode getPerformanceMode();
    
    // Fan control
    Result setFanDuty(FanType fan, uint8_t duty);
    Result setFanCurve(const FanCurve& curve);
    FanSpeeds getFanSpeeds();
    Result enableFanBoost(bool enable);
    
    // Temperature monitoring
    SystemTemperatures getTemperatures();
    
    // Power control
    Result setPowerLimits(uint32_t pl1, uint32_t pl2);
    Result setTCCOffset(int8_t offset);
    PowerConfig getPowerConfig();
    
    // Keyboard RGB
    Result setKeyboardEnabled(bool enabled);
    Result setKeyboardColor(const RGBColor& color);
    Result setKeyboardZoneColor(uint8_t zone, const RGBColor& color);
    Result setKeyboardEffect(KeyboardEffect effect);
    Result setKeyboardBrightness(uint8_t brightness);
    KeyboardConfig getKeyboardConfig();
    
    // Light bar
    Result setLightbarEnabled(bool enabled);
    Result setLightbarColor(const RGBColor& color);
    
    // Battery
    BatteryStatus getBatteryStatus();
    Result setBatteryProtectionMode(BatteryStatus::ProtectionMode mode);
    
    // dGPU control
    Result setDGPUEnabled(bool enabled);
    bool isDGPUActive();
    
    // Full system status
    SystemStatus getSystemStatus();
    
    // Register driver (for different hardware)
    void setDriver(std::unique_ptr<IECDriver> driver);
    
private:
    class Impl;
    std::unique_ptr<Impl> pImpl;
    
    std::unique_ptr<IECDriver> m_driver;
    std::mutex m_mutex;
    bool m_initialized = false;
    HardwareInfo m_hwInfo;
    
    // EC register helpers
    Result ecRead(uint8_t reg, uint8_t& value);
    Result ecWrite(uint8_t reg, uint8_t value);
    Result ecWaitIBF();
    Result ecWaitOBF();
};

/**
 * Clevo EC Driver implementation
 * For Clevo/Tongfang based laptops (PcCom Revolt series)
 */
class ClevoECDriver : public IECDriver {
public:
    ClevoECDriver();
    ~ClevoECDriver() override;
    
    Result initialize() override;
    void shutdown() override;
    bool isInitialized() const override;
    
    Result readByte(uint8_t reg, uint8_t& value) override;
    Result writeByte(uint8_t reg, uint8_t value) override;
    Result readBytes(uint8_t reg, uint8_t* buffer, size_t count) override;
    Result writeBytes(uint8_t reg, const uint8_t* buffer, size_t count) override;
    
private:
    int m_ecFd = -1;
    bool m_initialized = false;
    bool m_useDirectIO = false;
    
    // EC I/O ports
    static constexpr uint16_t EC_DATA_PORT = 0x62;
    static constexpr uint16_t EC_CMD_PORT = 0x66;
    
    // EC commands
    static constexpr uint8_t EC_CMD_READ = 0x80;
    static constexpr uint8_t EC_CMD_WRITE = 0x81;
    
    Result openECSysFS();
    Result openDirectIO();
};

/**
 * ACPI/WMI Driver implementation
 * Alternative method using acpi_call kernel module
 */
class ACPICallDriver : public IECDriver {
public:
    ACPICallDriver();
    ~ACPICallDriver() override;
    
    Result initialize() override;
    void shutdown() override;
    bool isInitialized() const override;
    
    Result readByte(uint8_t reg, uint8_t& value) override;
    Result writeByte(uint8_t reg, uint8_t value) override;
    Result readBytes(uint8_t reg, uint8_t* buffer, size_t count) override;
    Result writeBytes(uint8_t reg, const uint8_t* buffer, size_t count) override;
    
    // WMI method calls
    Result callWMIMethod(const std::string& method, uint32_t arg, uint32_t& result);
    
private:
    int m_acpiFd = -1;
    bool m_initialized = false;
    std::string m_wmiPath;
};

} // namespace revolt
