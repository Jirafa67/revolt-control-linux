/**
 * Fan Control Page implementation
 */

#include "revolt/gui/fan_page.hpp"
#include "revolt/gui/main_window.hpp"

namespace revolt::gui {

FanPage::FanPage(MainWindow& parent)
    : Gtk::Box(Gtk::Orientation::VERTICAL, 10)
    , m_parent(parent) {
    
    set_margin(15);
    setupUI();
}

void FanPage::setupUI() {
    // Fan gauges at top
    setupFanGauges();
    
    // Fan mode selector
    setupFanModeSelector();
    
    // Manual controls (expandable)
    setupManualControls();
    
    // Profile selector
    setupProfileSelector();
}

void FanPage::setupFanGauges() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Current Status");
    append(*frame);
    
    m_gaugesBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 30);
    m_gaugesBox->set_margin(15);
    m_gaugesBox->set_halign(Gtk::Align::CENTER);
    frame->set_child(*m_gaugesBox);
    
    // CPU Fan gauge
    auto cpuBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 8);
    cpuBox->set_size_request(200, -1);
    
    auto cpuLabel = Gtk::make_managed<Gtk::Label>();
    cpuLabel->set_markup("<b>CPU Fan</b>");
    cpuBox->append(*cpuLabel);
    
    m_cpuFanGauge = Gtk::make_managed<Gtk::LevelBar>();
    m_cpuFanGauge->set_min_value(0);
    m_cpuFanGauge->set_max_value(100);
    m_cpuFanGauge->set_size_request(180, 25);
    m_cpuFanGauge->add_offset_value("low", 30);
    m_cpuFanGauge->add_offset_value("medium", 60);
    m_cpuFanGauge->add_offset_value("high", 85);
    cpuBox->append(*m_cpuFanGauge);
    
    auto cpuInfoBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 20);
    cpuInfoBox->set_halign(Gtk::Align::CENTER);
    
    m_cpuTempValue = Gtk::make_managed<Gtk::Label>("-- °C");
    m_cpuTempValue->add_css_class("temperature-large");
    cpuInfoBox->append(*m_cpuTempValue);
    
    m_cpuRpmValue = Gtk::make_managed<Gtk::Label>("-- RPM");
    cpuInfoBox->append(*m_cpuRpmValue);
    
    cpuBox->append(*cpuInfoBox);
    m_gaugesBox->append(*cpuBox);
    
    // Separator
    auto sep = Gtk::make_managed<Gtk::Separator>(Gtk::Orientation::VERTICAL);
    m_gaugesBox->append(*sep);
    
    // GPU Fan gauge
    auto gpuBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 8);
    gpuBox->set_size_request(200, -1);
    
    auto gpuLabel = Gtk::make_managed<Gtk::Label>();
    gpuLabel->set_markup("<b>GPU Fan</b>");
    gpuBox->append(*gpuLabel);
    
    m_gpuFanGauge = Gtk::make_managed<Gtk::LevelBar>();
    m_gpuFanGauge->set_min_value(0);
    m_gpuFanGauge->set_max_value(100);
    m_gpuFanGauge->set_size_request(180, 25);
    m_gpuFanGauge->add_offset_value("low", 30);
    m_gpuFanGauge->add_offset_value("medium", 60);
    m_gpuFanGauge->add_offset_value("high", 85);
    gpuBox->append(*m_gpuFanGauge);
    
    auto gpuInfoBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 20);
    gpuInfoBox->set_halign(Gtk::Align::CENTER);
    
    m_gpuTempValue = Gtk::make_managed<Gtk::Label>("-- °C");
    m_gpuTempValue->add_css_class("temperature-large");
    gpuInfoBox->append(*m_gpuTempValue);
    
    m_gpuRpmValue = Gtk::make_managed<Gtk::Label>("-- RPM");
    gpuInfoBox->append(*m_gpuRpmValue);
    
    gpuBox->append(*gpuInfoBox);
    m_gaugesBox->append(*gpuBox);
}

void FanPage::setupFanModeSelector() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Fan Mode");
    append(*frame);
    
    auto box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 15);
    box->set_margin(15);
    frame->set_child(*box);
    
    box->append(*Gtk::make_managed<Gtk::Label>("Control Mode:"));
    
    m_fanModeCombo = Gtk::make_managed<Gtk::ComboBoxText>();
    m_fanModeCombo->append("auto", "Automatic (Profile-based)");
    m_fanModeCombo->append("manual", "Manual Control");
    m_fanModeCombo->append("max", "Maximum Speed");
    m_fanModeCombo->set_active_id("auto");
    m_fanModeCombo->signal_changed().connect(
        sigc::mem_fun(*this, &FanPage::onFanModeChanged)
    );
    box->append(*m_fanModeCombo);
    
    // Fan boost switch
    auto boostBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 8);
    boostBox->set_margin_start(30);
    
    boostBox->append(*Gtk::make_managed<Gtk::Label>("Fan Boost:"));
    m_fanBoostSwitch = Gtk::make_managed<Gtk::Switch>();
    m_fanBoostSwitch->signal_state_set().connect(
        [this](bool state) {
            onFanBoostToggled();
            return false;
        }, false
    );
    boostBox->append(*m_fanBoostSwitch);
    box->append(*boostBox);
}

void FanPage::setupManualControls() {
    auto expander = Gtk::make_managed<Gtk::Expander>("Manual Fan Control");
    append(*expander);
    
    m_manualBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 15);
    m_manualBox->set_margin(15);
    expander->set_child(*m_manualBox);
    
    // CPU Fan slider
    auto cpuRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    cpuRow->append(*Gtk::make_managed<Gtk::Label>("CPU Fan:"));
    
    m_cpuFanScale = Gtk::make_managed<Gtk::Scale>(Gtk::Orientation::HORIZONTAL);
    m_cpuFanScale->set_range(0, 100);
    m_cpuFanScale->set_value(50);
    m_cpuFanScale->set_digits(0);
    m_cpuFanScale->set_hexpand(true);
    m_cpuFanScale->add_mark(0, Gtk::PositionType::BOTTOM, "0%");
    m_cpuFanScale->add_mark(50, Gtk::PositionType::BOTTOM, "50%");
    m_cpuFanScale->add_mark(100, Gtk::PositionType::BOTTOM, "100%");
    m_cpuFanScale->signal_value_changed().connect(
        sigc::mem_fun(*this, &FanPage::onCpuFanChanged)
    );
    cpuRow->append(*m_cpuFanScale);
    
    m_cpuDutyLabel = Gtk::make_managed<Gtk::Label>("50%");
    m_cpuDutyLabel->set_size_request(50, -1);
    cpuRow->append(*m_cpuDutyLabel);
    
    m_manualBox->append(*cpuRow);
    
    // GPU Fan slider
    auto gpuRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    gpuRow->append(*Gtk::make_managed<Gtk::Label>("GPU Fan:"));
    
    m_gpuFanScale = Gtk::make_managed<Gtk::Scale>(Gtk::Orientation::HORIZONTAL);
    m_gpuFanScale->set_range(0, 100);
    m_gpuFanScale->set_value(50);
    m_gpuFanScale->set_digits(0);
    m_gpuFanScale->set_hexpand(true);
    m_gpuFanScale->add_mark(0, Gtk::PositionType::BOTTOM, "0%");
    m_gpuFanScale->add_mark(50, Gtk::PositionType::BOTTOM, "50%");
    m_gpuFanScale->add_mark(100, Gtk::PositionType::BOTTOM, "100%");
    m_gpuFanScale->signal_value_changed().connect(
        sigc::mem_fun(*this, &FanPage::onGpuFanChanged)
    );
    gpuRow->append(*m_gpuFanScale);
    
    m_gpuDutyLabel = Gtk::make_managed<Gtk::Label>("50%");
    m_gpuDutyLabel->set_size_request(50, -1);
    gpuRow->append(*m_gpuDutyLabel);
    
    m_manualBox->append(*gpuRow);
    
    // Initially disabled
    m_manualBox->set_sensitive(false);
}

void FanPage::setupProfileSelector() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Fan Profiles");
    append(*frame);
    
    auto box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 15);
    box->set_margin(15);
    frame->set_child(*box);
    
    box->append(*Gtk::make_managed<Gtk::Label>("Profile:"));
    
    m_profileCombo = Gtk::make_managed<Gtk::ComboBoxText>();
    m_profileCombo->set_hexpand(true);
    box->append(*m_profileCombo);
    
    m_applyProfileBtn = Gtk::make_managed<Gtk::Button>("Apply");
    m_applyProfileBtn->add_css_class("suggested-action");
    m_applyProfileBtn->signal_clicked().connect(
        sigc::mem_fun(*this, &FanPage::onApplyProfile)
    );
    box->append(*m_applyProfileBtn);
    
    // Load profiles into combo
    refresh();
}

void FanPage::refresh() {
    // Clear and reload profiles
    m_profileCombo->remove_all();
    
    // Get profile names from parent's profile manager
    // For now, add some default ones
    m_profileCombo->append("M1T1", "Mode 1 - Balanced");
    m_profileCombo->append("M2T1", "Mode 2 - Performance");
    m_profileCombo->append("M3T1", "Mode 3 - Silent");
    m_profileCombo->set_active(0);
}

void FanPage::updateStatus(const SystemTemperatures& temps, const FanSpeeds& fans) {
    // Update gauges
    m_cpuFanGauge->set_value(fans.cpu_duty);
    m_gpuFanGauge->set_value(fans.gpu_duty);
    
    // Update labels
    m_cpuTempValue->set_text(std::to_string(temps.cpu_temp) + " °C");
    m_gpuTempValue->set_text(std::to_string(temps.gpu_temp) + " °C");
    m_cpuRpmValue->set_text(std::to_string(fans.cpu_rpm) + " RPM");
    m_gpuRpmValue->set_text(std::to_string(fans.gpu_rpm) + " RPM");
}

void FanPage::onFanModeChanged() {
    auto mode = m_fanModeCombo->get_active_id();
    
    if (mode == "manual") {
        m_manualMode = true;
        m_manualBox->set_sensitive(true);
    } else {
        m_manualMode = false;
        m_manualBox->set_sensitive(false);
        
        if (mode == "max") {
            m_parent.getEC().setFanDuty(FanType::CPU, 100);
            m_parent.getEC().setFanDuty(FanType::GPU, 100);
        }
    }
}

void FanPage::onCpuFanChanged() {
    if (!m_manualMode) return;
    
    int duty = static_cast<int>(m_cpuFanScale->get_value());
    m_cpuDutyLabel->set_text(std::to_string(duty) + "%");
    m_parent.getEC().setFanDuty(FanType::CPU, duty);
}

void FanPage::onGpuFanChanged() {
    if (!m_manualMode) return;
    
    int duty = static_cast<int>(m_gpuFanScale->get_value());
    m_gpuDutyLabel->set_text(std::to_string(duty) + "%");
    m_parent.getEC().setFanDuty(FanType::GPU, duty);
}

void FanPage::onProfileSelected() {
    // Nothing immediate, wait for apply button
}

void FanPage::onFanBoostToggled() {
    bool enabled = m_fanBoostSwitch->get_active();
    m_parent.getEC().enableFanBoost(enabled);
}

void FanPage::onApplyProfile() {
    auto profileId = m_profileCombo->get_active_id();
    if (profileId.empty()) return;
    
    // TODO: Apply profile through FanProfileManager
    // m_parent.getEC()...
}

} // namespace revolt::gui
