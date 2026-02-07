#pragma once

#include <gtkmm.h>
#include "revolt/ec_controller.hpp"

namespace revolt::gui {

class MainWindow;

/**
 * Power and performance mode page
 */
class PowerPage : public Gtk::Box {
public:
    PowerPage(MainWindow& parent);
    virtual ~PowerPage() = default;
    
    void refresh();
    void updateStatus(const SystemStatus& status);
    
private:
    void setupUI();
    void setupModeSelector();
    void setupPowerLimits();
    void setupBatterySection();
    void setupDGPUSection();
    
    // Signal handlers
    void onModeChanged();
    void onPL1Changed();
    void onPL2Changed();
    void onTCCChanged();
    void onBatteryModeChanged();
    void onDGPUToggled();
    
    MainWindow& m_parent;
    
    // Mode buttons
    Gtk::Box* m_modeButtonsBox = nullptr;
    std::vector<Gtk::ToggleButton*> m_modeButtons;
    PerformanceMode m_currentMode = PerformanceMode::Balance;
    
    // Power limits
    Gtk::Box* m_powerLimitsBox = nullptr;
    Gtk::SpinButton* m_pl1Spin = nullptr;
    Gtk::SpinButton* m_pl2Spin = nullptr;
    Gtk::SpinButton* m_tccSpin = nullptr;
    Gtk::Switch* m_dynamicBoostSwitch = nullptr;
    
    // Battery
    Gtk::Box* m_batteryBox = nullptr;
    Gtk::LevelBar* m_batteryLevel = nullptr;
    Gtk::Label* m_batteryPercentLabel = nullptr;
    Gtk::Label* m_batteryStatusLabel = nullptr;
    Gtk::ComboBoxText* m_batteryModeCombo = nullptr;
    
    // dGPU
    Gtk::Box* m_dgpuBox = nullptr;
    Gtk::Switch* m_dgpuSwitch = nullptr;
    Gtk::Label* m_dgpuStatusLabel = nullptr;
};

} // namespace revolt::gui
