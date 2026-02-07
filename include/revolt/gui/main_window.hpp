#pragma once

#include <gtkmm.h>
#include <memory>
#include "revolt/ec_controller.hpp"
#include "revolt/keyboard_rgb.hpp"
#include "revolt/fan_control.hpp"
#include "revolt/config_manager.hpp"

namespace revolt::gui {

class FanPage;
class PowerPage;
class KeyboardPage;
class StatusBar;

/**
 * Main application window
 */
class MainWindow : public Gtk::ApplicationWindow {
public:
    MainWindow(BaseObjectType* cobject, 
               const Glib::RefPtr<Gtk::Builder>& builder);
    virtual ~MainWindow();
    
    static MainWindow* create();
    
    // Initialize hardware controllers
    bool initializeHardware();
    
    // Get controllers
    ECController& getEC() { return m_ec; }
    KeyboardController& getKeyboard() { return m_keyboard; }
    ConfigManager& getConfig() { return m_config; }
    
protected:
    void on_show() override;
    
private:
    void setupUI();
    void setupHeaderBar();
    void setupStack();
    void setupStatusBar();
    void connectSignals();
    void loadSettings();
    void saveSettings();
    
    // Update timer
    bool onUpdateTimer();
    void updateStatus();
    
    // Header bar actions
    void onMinimizeToTray();
    void onShowAbout();
    void onRefresh();
    
    // Hardware controllers
    ECController m_ec;
    KeyboardController m_keyboard;
    FanProfileManager m_fanProfiles;
    ConfigManager m_config;
    
    // UI components
    Gtk::HeaderBar* m_headerBar = nullptr;
    Gtk::Stack* m_stack = nullptr;
    Gtk::StackSwitcher* m_stackSwitcher = nullptr;
    Gtk::Box* m_statusBar = nullptr;
    Gtk::Label* m_cpuTempLabel = nullptr;
    Gtk::Label* m_gpuTempLabel = nullptr;
    Gtk::Label* m_cpuFanLabel = nullptr;
    Gtk::Label* m_gpuFanLabel = nullptr;
    Gtk::Label* m_modeLabel = nullptr;
    
    // Pages
    std::unique_ptr<FanPage> m_fanPage;
    std::unique_ptr<PowerPage> m_powerPage;
    std::unique_ptr<KeyboardPage> m_keyboardPage;
    
    // Timer
    sigc::connection m_updateTimer;
    
    // Builder
    Glib::RefPtr<Gtk::Builder> m_builder;
};

/**
 * Main GTK Application
 */
class RevoltApplication : public Gtk::Application {
public:
    static Glib::RefPtr<RevoltApplication> create();
    
protected:
    RevoltApplication();
    
    void on_startup() override;
    void on_activate() override;
    
private:
    void createWindow();
    void onQuit();
    void onAbout();
    void onPreferences();
    
    MainWindow* m_window = nullptr;
};

} // namespace revolt::gui
