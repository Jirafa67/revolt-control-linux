#pragma once

#include <gtkmm.h>
#include "revolt/ec_controller.hpp"
#include "revolt/fan_control.hpp"

namespace revolt::gui {

class MainWindow;

/**
 * Fan control page with curves and manual control
 */
class FanPage : public Gtk::Box {
public:
    FanPage(MainWindow& parent);
    virtual ~FanPage() = default;
    
    void refresh();
    void updateStatus(const SystemTemperatures& temps, const FanSpeeds& fans);
    
private:
    void setupUI();
    void setupFanGauges();
    void setupFanModeSelector();
    void setupManualControls();
    void setupProfileSelector();
    void setupFanCurveEditor();
    
    // Signal handlers
    void onFanModeChanged();
    void onCpuFanChanged();
    void onGpuFanChanged();
    void onProfileSelected();
    void onFanBoostToggled();
    void onApplyProfile();
    
    MainWindow& m_parent;
    
    // Fan gauges
    Gtk::Box* m_gaugesBox = nullptr;
    Gtk::LevelBar* m_cpuFanGauge = nullptr;
    Gtk::LevelBar* m_gpuFanGauge = nullptr;
    Gtk::Label* m_cpuTempValue = nullptr;
    Gtk::Label* m_gpuTempValue = nullptr;
    Gtk::Label* m_cpuRpmValue = nullptr;
    Gtk::Label* m_gpuRpmValue = nullptr;
    
    // Mode selector
    Gtk::ComboBoxText* m_fanModeCombo = nullptr;
    Gtk::Switch* m_fanBoostSwitch = nullptr;
    
    // Manual controls
    Gtk::Box* m_manualBox = nullptr;
    Gtk::Scale* m_cpuFanScale = nullptr;
    Gtk::Scale* m_gpuFanScale = nullptr;
    Gtk::Label* m_cpuDutyLabel = nullptr;
    Gtk::Label* m_gpuDutyLabel = nullptr;
    
    // Profile selector
    Gtk::ComboBoxText* m_profileCombo = nullptr;
    Gtk::Button* m_applyProfileBtn = nullptr;
    
    // Fan curve editor (simplified)
    Gtk::DrawingArea* m_curveCanvas = nullptr;
    
    bool m_manualMode = false;
};

} // namespace revolt::gui
