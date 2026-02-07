/**
 * Main Window implementation
 */

#include "revolt/gui/main_window.hpp"
#include "revolt/gui/fan_page.hpp"
#include "revolt/gui/power_page.hpp"
#include "revolt/gui/keyboard_page.hpp"
#include <iostream>

namespace revolt::gui {

// ============================================================================
// RevoltApplication
// ============================================================================

Glib::RefPtr<RevoltApplication> RevoltApplication::create() {
    return Glib::make_refptr_for_instance<RevoltApplication>(
        new RevoltApplication()
    );
}

RevoltApplication::RevoltApplication()
    : Gtk::Application("org.revolt.control", Gio::Application::Flags::DEFAULT_FLAGS) {
}

void RevoltApplication::on_startup() {
    Gtk::Application::on_startup();
    
    // Load CSS stylesheet
    auto cssProvider = Gtk::CssProvider::create();
    try {
        // Try system-installed path first
        std::string cssPath = "/usr/share/revolt-control/style.css";
        if (Glib::file_test(cssPath, Glib::FileTest::EXISTS)) {
            cssProvider->load_from_path(cssPath);
        } else {
            // Try local path for development
            cssPath = "resources/style.css";
            if (Glib::file_test(cssPath, Glib::FileTest::EXISTS)) {
                cssProvider->load_from_path(cssPath);
            }
        }
        
        Gtk::StyleContext::add_provider_for_display(
            Gdk::Display::get_default(),
            cssProvider,
            GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
        );
    } catch (const Glib::Error& e) {
        std::cerr << "Failed to load CSS: " << e.what() << std::endl;
    }
    
    // Add application actions
    add_action("quit", sigc::mem_fun(*this, &RevoltApplication::onQuit));
    add_action("about", sigc::mem_fun(*this, &RevoltApplication::onAbout));
    add_action("preferences", sigc::mem_fun(*this, &RevoltApplication::onPreferences));
    
    // Set accelerators
    set_accel_for_action("app.quit", "<Ctrl>Q");
    set_accel_for_action("app.preferences", "<Ctrl>comma");
}

void RevoltApplication::on_activate() {
    if (!m_window) {
        createWindow();
    }
    m_window->present();
}

void RevoltApplication::createWindow() {
    m_window = MainWindow::create();
    add_window(*m_window);
    
    // Initialize hardware
    if (!m_window->initializeHardware()) {
        auto dialog = Gtk::AlertDialog::create(
            "Failed to initialize hardware controllers.\n"
            "Make sure the required kernel modules are loaded:\n"
            "sudo modprobe ec_sys write_support=1"
        );
        dialog->show(*m_window);
    }
}

void RevoltApplication::onQuit() {
    if (m_window) {
        m_window->close();
    }
    quit();
}

void RevoltApplication::onAbout() {
    auto dialog = Gtk::AboutDialog();
    dialog.set_program_name("Revolt Control Center");
    dialog.set_version("1.0.0");
    dialog.set_comments("Control center for PcCom Revolt gaming laptops on Linux");
    dialog.set_copyright("© 2024");
    dialog.set_license_type(Gtk::License::GPL_3_0);
    dialog.set_website("https://github.com/revolt-control");
    
    std::vector<Glib::ustring> authors = {"Revolt Control Contributors"};
    dialog.set_authors(authors);
    
    if (m_window) {
        dialog.set_transient_for(*m_window);
    }
    dialog.set_modal(true);
    dialog.present();
}

void RevoltApplication::onPreferences() {
    // TODO: Implement preferences dialog
}

// ============================================================================
// MainWindow
// ============================================================================

MainWindow::MainWindow(BaseObjectType* cobject, 
                       const Glib::RefPtr<Gtk::Builder>& builder)
    : Gtk::ApplicationWindow(cobject)
    , m_builder(builder)
    , m_fanProfiles(m_ec) {
    
    setupUI();
    connectSignals();
}

MainWindow::~MainWindow() {
    if (m_updateTimer.connected()) {
        m_updateTimer.disconnect();
    }
    
    saveSettings();
    m_ec.shutdown();
    m_keyboard.shutdown();
}

MainWindow* MainWindow::create() {
    auto builder = Gtk::Builder::create();
    
    // Build UI programmatically since we don't have a .ui file
    auto window = new MainWindow(nullptr, builder);
    return window;
}

// Custom constructor for programmatic creation
MainWindow::MainWindow(std::nullptr_t, const Glib::RefPtr<Gtk::Builder>& builder)
    : Gtk::ApplicationWindow()
    , m_builder(builder)
    , m_fanProfiles(m_ec) {
    
    setupUI();
    connectSignals();
}

bool MainWindow::initializeHardware() {
    // Initialize EC controller
    auto result = m_ec.initialize();
    if (!result.ok()) {
        std::cerr << "EC initialization failed: " << result.message << std::endl;
        return false;
    }
    
    // Initialize keyboard (optional, may fail on some hardware)
    result = m_keyboard.initialize();
    if (!result.ok()) {
        std::cerr << "Keyboard initialization warning: " << result.message << std::endl;
        // Continue anyway, keyboard control just won't work
    }
    
    // Initialize config
    m_config.initialize();
    
    // Load fan profiles
    m_fanProfiles.loadProfiles(m_config.getPaths().profilesDir);
    
    // Load settings
    loadSettings();
    
    return true;
}

void MainWindow::setupUI() {
    set_title("Revolt Control Center");
    set_default_size(900, 700);
    
    // Main layout
    auto mainBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 0);
    set_child(*mainBox);
    
    // Header bar
    setupHeaderBar();
    
    // Stack switcher + Stack
    m_stackSwitcher = Gtk::make_managed<Gtk::StackSwitcher>();
    m_stackSwitcher->set_margin(10);
    mainBox->append(*m_stackSwitcher);
    
    setupStack();
    m_stackSwitcher->set_stack(*m_stack);
    mainBox->append(*m_stack);
    
    // Status bar
    setupStatusBar();
    mainBox->append(*m_statusBar);
}

void MainWindow::setupHeaderBar() {
    m_headerBar = Gtk::make_managed<Gtk::HeaderBar>();
    set_titlebar(*m_headerBar);
    
    // Logo/Title
    auto titleBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 6);
    auto titleLabel = Gtk::make_managed<Gtk::Label>();
    titleLabel->set_markup("<b>Revolt Control Center</b>");
    titleBox->append(*titleLabel);
    m_headerBar->set_title_widget(*titleBox);
    
    // Refresh button
    auto refreshBtn = Gtk::make_managed<Gtk::Button>();
    refreshBtn->set_icon_name("view-refresh-symbolic");
    refreshBtn->set_tooltip_text("Refresh status");
    refreshBtn->signal_clicked().connect(sigc::mem_fun(*this, &MainWindow::onRefresh));
    m_headerBar->pack_start(*refreshBtn);
    
    // Menu button
    auto menuBtn = Gtk::make_managed<Gtk::MenuButton>();
    menuBtn->set_icon_name("open-menu-symbolic");
    
    auto menu = Gio::Menu::create();
    menu->append("About", "app.about");
    menu->append("Preferences", "app.preferences");
    menu->append("Quit", "app.quit");
    
    auto popover = Gtk::make_managed<Gtk::PopoverMenu>(menu);
    menuBtn->set_popover(*popover);
    m_headerBar->pack_end(*menuBtn);
    
    // Minimize to tray button
    auto trayBtn = Gtk::make_managed<Gtk::Button>();
    trayBtn->set_icon_name("go-down-symbolic");
    trayBtn->set_tooltip_text("Minimize to tray");
    trayBtn->signal_clicked().connect(sigc::mem_fun(*this, &MainWindow::onMinimizeToTray));
    m_headerBar->pack_end(*trayBtn);
}

void MainWindow::setupStack() {
    m_stack = Gtk::make_managed<Gtk::Stack>();
    m_stack->set_transition_type(Gtk::StackTransitionType::SLIDE_LEFT_RIGHT);
    m_stack->set_vexpand(true);
    m_stack->set_hexpand(true);
    
    // Create pages
    m_fanPage = std::make_unique<FanPage>(*this);
    m_powerPage = std::make_unique<PowerPage>(*this);
    m_keyboardPage = std::make_unique<KeyboardPage>(*this);
    
    // Add pages to stack
    m_stack->add(*m_fanPage, "fans", "Fans");
    m_stack->add(*m_powerPage, "power", "Performance");
    m_stack->add(*m_keyboardPage, "keyboard", "Keyboard RGB");
}

void MainWindow::setupStatusBar() {
    m_statusBar = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 20);
    m_statusBar->set_margin(10);
    m_statusBar->add_css_class("status-bar");
    
    // CPU temp
    auto cpuBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 5);
    cpuBox->append(*Gtk::make_managed<Gtk::Label>("CPU:"));
    m_cpuTempLabel = Gtk::make_managed<Gtk::Label>("--°C");
    m_cpuTempLabel->add_css_class("temperature");
    cpuBox->append(*m_cpuTempLabel);
    m_cpuFanLabel = Gtk::make_managed<Gtk::Label>("-- RPM");
    cpuBox->append(*m_cpuFanLabel);
    m_statusBar->append(*cpuBox);
    
    // GPU temp
    auto gpuBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 5);
    gpuBox->append(*Gtk::make_managed<Gtk::Label>("GPU:"));
    m_gpuTempLabel = Gtk::make_managed<Gtk::Label>("--°C");
    m_gpuTempLabel->add_css_class("temperature");
    gpuBox->append(*m_gpuTempLabel);
    m_gpuFanLabel = Gtk::make_managed<Gtk::Label>("-- RPM");
    gpuBox->append(*m_gpuFanLabel);
    m_statusBar->append(*gpuBox);
    
    // Separator
    auto sep = Gtk::make_managed<Gtk::Separator>(Gtk::Orientation::VERTICAL);
    m_statusBar->append(*sep);
    
    // Mode
    auto modeBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 5);
    modeBox->append(*Gtk::make_managed<Gtk::Label>("Mode:"));
    m_modeLabel = Gtk::make_managed<Gtk::Label>("--");
    m_modeLabel->add_css_class("mode-label");
    modeBox->append(*m_modeLabel);
    m_statusBar->append(*modeBox);
}

void MainWindow::connectSignals() {
    // Nothing special here for now
}

void MainWindow::on_show() {
    Gtk::ApplicationWindow::on_show();
    
    // Start update timer (1 second interval)
    m_updateTimer = Glib::signal_timeout().connect(
        sigc::mem_fun(*this, &MainWindow::onUpdateTimer),
        1000
    );
    
    // Initial update
    updateStatus();
}

bool MainWindow::onUpdateTimer() {
    updateStatus();
    return true;  // Continue timer
}

void MainWindow::updateStatus() {
    if (!m_ec.isInitialized()) return;
    
    auto status = m_ec.getSystemStatus();
    
    // Update status bar
    m_cpuTempLabel->set_text(std::to_string(status.temps.cpu_temp) + "°C");
    m_gpuTempLabel->set_text(std::to_string(status.temps.gpu_temp) + "°C");
    m_cpuFanLabel->set_text(std::to_string(status.fans.cpu_rpm) + " RPM");
    m_gpuFanLabel->set_text(std::to_string(status.fans.gpu_rpm) + " RPM");
    
    // Color code temperatures
    auto setTempColor = [](Gtk::Label* label, int temp) {
        label->remove_css_class("temp-normal");
        label->remove_css_class("temp-warm");
        label->remove_css_class("temp-hot");
        
        if (temp < 60) {
            label->add_css_class("temp-normal");
        } else if (temp < 80) {
            label->add_css_class("temp-warm");
        } else {
            label->add_css_class("temp-hot");
        }
    };
    
    setTempColor(m_cpuTempLabel, status.temps.cpu_temp);
    setTempColor(m_gpuTempLabel, status.temps.gpu_temp);
    
    // Update mode label
    const char* modeStr = "Unknown";
    switch (status.current_mode) {
        case PerformanceMode::Office: modeStr = "Office"; break;
        case PerformanceMode::Gaming: modeStr = "Gaming"; break;
        case PerformanceMode::Turbo: modeStr = "Turbo"; break;
        case PerformanceMode::Silent: modeStr = "Silent"; break;
        case PerformanceMode::Balance: modeStr = "Balance"; break;
        case PerformanceMode::Mode20dB: modeStr = "20dB"; break;
        case PerformanceMode::Custom: modeStr = "Custom"; break;
    }
    m_modeLabel->set_text(modeStr);
    
    // Update pages
    m_fanPage->updateStatus(status.temps, status.fans);
    m_powerPage->updateStatus(status);
}

void MainWindow::onMinimizeToTray() {
    hide();
    // TODO: Implement proper system tray integration
}

void MainWindow::onShowAbout() {
    // Handled by application action
}

void MainWindow::onRefresh() {
    updateStatus();
    m_fanPage->refresh();
    m_powerPage->refresh();
    m_keyboardPage->refresh();
}

void MainWindow::loadSettings() {
    m_config.loadSettings();
}

void MainWindow::saveSettings() {
    m_config.saveSettings();
}

} // namespace revolt::gui
