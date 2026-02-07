/**
 * Power/Performance Page implementation
 */

#include "revolt/gui/power_page.hpp"
#include "revolt/gui/main_window.hpp"

namespace revolt::gui {

PowerPage::PowerPage(MainWindow& parent)
    : Gtk::Box(Gtk::Orientation::VERTICAL, 10)
    , m_parent(parent) {
    
    set_margin(15);
    setupUI();
}

void PowerPage::setupUI() {
    setupModeSelector();
    setupPowerLimits();
    setupBatterySection();
    setupDGPUSection();
}

void PowerPage::setupModeSelector() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Performance Mode");
    append(*frame);
    
    auto box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 15);
    box->set_margin(15);
    frame->set_child(*box);
    
    // Mode buttons in a flow box for better layout
    m_modeButtonsBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    m_modeButtonsBox->set_halign(Gtk::Align::CENTER);
    box->append(*m_modeButtonsBox);
    
    struct ModeInfo {
        PerformanceMode mode;
        const char* name;
        const char* icon;
        const char* tooltip;
    };
    
    std::vector<ModeInfo> modes = {
        {PerformanceMode::Silent, "Silent", "audio-volume-muted-symbolic", "Minimal noise, reduced performance"},
        {PerformanceMode::Office, "Office", "accessories-text-editor-symbolic", "Balanced for productivity"},
        {PerformanceMode::Balance, "Balance", "preferences-system-symbolic", "Balanced performance and noise"},
        {PerformanceMode::Gaming, "Gaming", "input-gaming-symbolic", "Gaming performance"},
        {PerformanceMode::Turbo, "Turbo", "utilities-system-monitor-symbolic", "Maximum performance"},
    };
    
    Gtk::ToggleButton* firstBtn = nullptr;
    
    for (const auto& mode : modes) {
        auto btn = Gtk::make_managed<Gtk::ToggleButton>();
        
        auto btnBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 5);
        btnBox->set_margin(8);
        
        auto icon = Gtk::make_managed<Gtk::Image>();
        icon->set_from_icon_name(mode.icon);
        icon->set_pixel_size(32);
        btnBox->append(*icon);
        
        auto label = Gtk::make_managed<Gtk::Label>(mode.name);
        btnBox->append(*label);
        
        btn->set_child(*btnBox);
        btn->set_tooltip_text(mode.tooltip);
        btn->set_size_request(100, 80);
        
        // Group toggle buttons
        if (firstBtn) {
            btn->set_group(*firstBtn);
        } else {
            firstBtn = btn;
        }
        
        // Store mode in button data
        btn->set_data("mode", reinterpret_cast<void*>(static_cast<int>(mode.mode)));
        
        btn->signal_toggled().connect([this, btn]() {
            if (btn->get_active()) {
                int modeInt = reinterpret_cast<intptr_t>(btn->get_data("mode"));
                m_currentMode = static_cast<PerformanceMode>(modeInt);
                onModeChanged();
            }
        });
        
        m_modeButtons.push_back(btn);
        m_modeButtonsBox->append(*btn);
    }
    
    // Select Balance by default
    if (m_modeButtons.size() > 2) {
        m_modeButtons[2]->set_active(true);
    }
}

void PowerPage::setupPowerLimits() {
    auto expander = Gtk::make_managed<Gtk::Expander>("Advanced Power Settings");
    append(*expander);
    
    m_powerLimitsBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
    m_powerLimitsBox->set_margin(15);
    expander->set_child(*m_powerLimitsBox);
    
    // PL1
    auto pl1Row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    pl1Row->append(*Gtk::make_managed<Gtk::Label>("PL1 (Sustained):"));
    
    m_pl1Spin = Gtk::make_managed<Gtk::SpinButton>();
    m_pl1Spin->set_range(15, 125);
    m_pl1Spin->set_increments(5, 10);
    m_pl1Spin->set_value(45);
    m_pl1Spin->signal_value_changed().connect(
        sigc::mem_fun(*this, &PowerPage::onPL1Changed)
    );
    pl1Row->append(*m_pl1Spin);
    pl1Row->append(*Gtk::make_managed<Gtk::Label>("W"));
    m_powerLimitsBox->append(*pl1Row);
    
    // PL2
    auto pl2Row = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    pl2Row->append(*Gtk::make_managed<Gtk::Label>("PL2 (Boost):"));
    
    m_pl2Spin = Gtk::make_managed<Gtk::SpinButton>();
    m_pl2Spin->set_range(15, 150);
    m_pl2Spin->set_increments(5, 10);
    m_pl2Spin->set_value(80);
    m_pl2Spin->signal_value_changed().connect(
        sigc::mem_fun(*this, &PowerPage::onPL2Changed)
    );
    pl2Row->append(*m_pl2Spin);
    pl2Row->append(*Gtk::make_managed<Gtk::Label>("W"));
    m_powerLimitsBox->append(*pl2Row);
    
    // TCC Offset
    auto tccRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    tccRow->append(*Gtk::make_managed<Gtk::Label>("TCC Offset:"));
    
    m_tccSpin = Gtk::make_managed<Gtk::SpinButton>();
    m_tccSpin->set_range(0, 15);
    m_tccSpin->set_increments(1, 5);
    m_tccSpin->set_value(0);
    m_tccSpin->set_tooltip_text("Reduce max temperature by this many degrees");
    m_tccSpin->signal_value_changed().connect(
        sigc::mem_fun(*this, &PowerPage::onTCCChanged)
    );
    tccRow->append(*m_tccSpin);
    tccRow->append(*Gtk::make_managed<Gtk::Label>("°C"));
    m_powerLimitsBox->append(*tccRow);
    
    // Dynamic Boost
    auto dbRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    dbRow->append(*Gtk::make_managed<Gtk::Label>("Dynamic Boost:"));
    
    m_dynamicBoostSwitch = Gtk::make_managed<Gtk::Switch>();
    m_dynamicBoostSwitch->set_tooltip_text("Allow power sharing between CPU and GPU");
    dbRow->append(*m_dynamicBoostSwitch);
    m_powerLimitsBox->append(*dbRow);
}

void PowerPage::setupBatterySection() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Battery");
    append(*frame);
    
    m_batteryBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 12);
    m_batteryBox->set_margin(15);
    frame->set_child(*m_batteryBox);
    
    // Battery level bar
    auto levelRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    
    auto battIcon = Gtk::make_managed<Gtk::Image>();
    battIcon->set_from_icon_name("battery-full-symbolic");
    battIcon->set_pixel_size(24);
    levelRow->append(*battIcon);
    
    m_batteryLevel = Gtk::make_managed<Gtk::LevelBar>();
    m_batteryLevel->set_min_value(0);
    m_batteryLevel->set_max_value(100);
    m_batteryLevel->set_value(80);
    m_batteryLevel->set_hexpand(true);
    m_batteryLevel->add_offset_value("low", 20);
    m_batteryLevel->add_offset_value("medium", 50);
    levelRow->append(*m_batteryLevel);
    
    m_batteryPercentLabel = Gtk::make_managed<Gtk::Label>("80%");
    levelRow->append(*m_batteryPercentLabel);
    
    m_batteryBox->append(*levelRow);
    
    // Status
    m_batteryStatusLabel = Gtk::make_managed<Gtk::Label>("Plugged in, not charging");
    m_batteryStatusLabel->set_halign(Gtk::Align::START);
    m_batteryBox->append(*m_batteryStatusLabel);
    
    // Protection mode
    auto modeRow = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    modeRow->append(*Gtk::make_managed<Gtk::Label>("Protection Mode:"));
    
    m_batteryModeCombo = Gtk::make_managed<Gtk::ComboBoxText>();
    m_batteryModeCombo->append("full", "Full Capacity (100%)");
    m_batteryModeCombo->append("balanced", "Balanced (80%)");
    m_batteryModeCombo->append("stationary", "Stationary (60%)");
    m_batteryModeCombo->set_active_id("full");
    m_batteryModeCombo->set_tooltip_text(
        "Limit charge level to extend battery lifespan"
    );
    m_batteryModeCombo->signal_changed().connect(
        sigc::mem_fun(*this, &PowerPage::onBatteryModeChanged)
    );
    modeRow->append(*m_batteryModeCombo);
    
    m_batteryBox->append(*modeRow);
}

void PowerPage::setupDGPUSection() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Discrete GPU");
    append(*frame);
    
    m_dgpuBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 15);
    m_dgpuBox->set_margin(15);
    frame->set_child(*m_dgpuBox);
    
    auto icon = Gtk::make_managed<Gtk::Image>();
    icon->set_from_icon_name("video-display-symbolic");
    icon->set_pixel_size(32);
    m_dgpuBox->append(*icon);
    
    auto infoBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 5);
    infoBox->set_hexpand(true);
    
    auto titleLabel = Gtk::make_managed<Gtk::Label>();
    titleLabel->set_markup("<b>NVIDIA GeForce RTX</b>");
    titleLabel->set_halign(Gtk::Align::START);
    infoBox->append(*titleLabel);
    
    m_dgpuStatusLabel = Gtk::make_managed<Gtk::Label>("Status: Active");
    m_dgpuStatusLabel->set_halign(Gtk::Align::START);
    infoBox->append(*m_dgpuStatusLabel);
    
    m_dgpuBox->append(*infoBox);
    
    // Power switch
    auto switchBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 5);
    switchBox->set_valign(Gtk::Align::CENTER);
    
    switchBox->append(*Gtk::make_managed<Gtk::Label>("Power"));
    m_dgpuSwitch = Gtk::make_managed<Gtk::Switch>();
    m_dgpuSwitch->set_active(true);
    m_dgpuSwitch->signal_state_set().connect(
        [this](bool state) {
            onDGPUToggled();
            return false;
        }, false
    );
    switchBox->append(*m_dgpuSwitch);
    
    m_dgpuBox->append(*switchBox);
}

void PowerPage::refresh() {
    // Refresh current state from hardware
}

void PowerPage::updateStatus(const SystemStatus& status) {
    // Update battery
    m_batteryLevel->set_value(status.battery.percentage);
    m_batteryPercentLabel->set_text(std::to_string(status.battery.percentage) + "%");
    
    std::string battStatus;
    if (status.battery.charging) {
        battStatus = "Charging";
    } else if (status.battery.ac_connected) {
        battStatus = "Plugged in, not charging";
    } else {
        battStatus = "On battery";
    }
    m_batteryStatusLabel->set_text(battStatus);
    
    // Update dGPU status
    m_dgpuStatusLabel->set_text(
        std::string("Status: ") + (status.dgpu_active ? "Active" : "Sleeping")
    );
    m_dgpuSwitch->set_active(status.dgpu_active);
    
    // Update power limits display
    m_pl1Spin->set_value(status.power.pl1);
    m_pl2Spin->set_value(status.power.pl2);
    m_tccSpin->set_value(status.power.tcc_offset);
}

void PowerPage::onModeChanged() {
    m_parent.getEC().setPerformanceMode(m_currentMode);
}

void PowerPage::onPL1Changed() {
    int pl1 = static_cast<int>(m_pl1Spin->get_value());
    m_parent.getEC().setPowerLimit(pl1, static_cast<int>(m_pl2Spin->get_value()));
}

void PowerPage::onPL2Changed() {
    int pl2 = static_cast<int>(m_pl2Spin->get_value());
    m_parent.getEC().setPowerLimit(static_cast<int>(m_pl1Spin->get_value()), pl2);
}

void PowerPage::onTCCChanged() {
    int tcc = static_cast<int>(m_tccSpin->get_value());
    m_parent.getEC().setTCCOffset(tcc);
}

void PowerPage::onBatteryModeChanged() {
    auto modeId = m_batteryModeCombo->get_active_id();
    
    BatteryStatus::ProtectionMode mode;
    if (modeId == "full") {
        mode = BatteryStatus::ProtectionMode::HighCapacity;
    } else if (modeId == "balanced") {
        mode = BatteryStatus::ProtectionMode::Balanced;
    } else {
        mode = BatteryStatus::ProtectionMode::Stationary;
    }
    
    m_parent.getEC().setBatteryProtectionMode(mode);
}

void PowerPage::onDGPUToggled() {
    bool enabled = m_dgpuSwitch->get_active();
    m_parent.getEC().setDGPUEnabled(enabled);
}

} // namespace revolt::gui
