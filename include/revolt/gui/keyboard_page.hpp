#pragma once

#include <gtkmm.h>
#include "revolt/keyboard_rgb.hpp"

namespace revolt::gui {

class MainWindow;

/**
 * Keyboard RGB control page with zone and per-key control
 */
class KeyboardPage : public Gtk::Box {
public:
    KeyboardPage(MainWindow& parent);
    virtual ~KeyboardPage() = default;
    
    void refresh();
    
private:
    void setupUI();
    void setupKeyboardToggle();
    void setupBrightnessControl();
    void setupZoneColors();
    void setupEffectSelector();
    void setupPerKeySection();
    void setupKeyboardVisual();
    void setupLightbarSection();
    void setupPresetButtons();
    
    // Signal handlers
    void onKeyboardToggled();
    void onBrightnessChanged();
    void onZoneColorChanged(int zone);
    void onEffectChanged();
    void onSpeedChanged();
    void onKeyClicked(KeyCode key);
    void onApplyPerKey();
    void onLoadPreset();
    void onSavePreset();
    void onPresetSelected(const std::string& preset);
    void onLightbarToggled();
    void onLightbarColorChanged();
    
    // Color picker helper
    void showColorPicker(const std::string& title, 
                        std::function<void(const RGBColor&)> callback);
    
    // Drawing
    void drawKeyboard(const Cairo::RefPtr<Cairo::Context>& cr, int width, int height);
    void drawKey(const Cairo::RefPtr<Cairo::Context>& cr,
                 KeyCode key, double x, double y, double w, double h);
    
    MainWindow& m_parent;
    
    // Main toggle
    Gtk::Switch* m_keyboardSwitch = nullptr;
    
    // Brightness
    Gtk::Scale* m_brightnessScale = nullptr;
    Gtk::Label* m_brightnessLabel = nullptr;
    
    // Zone colors
    Gtk::Box* m_zonesBox = nullptr;
    std::vector<Gtk::ColorButton*> m_zoneColorButtons;
    
    // Effects
    Gtk::ComboBoxText* m_effectCombo = nullptr;
    Gtk::Scale* m_speedScale = nullptr;
    
    // Per-key section
    Gtk::Expander* m_perKeyExpander = nullptr;
    Gtk::DrawingArea* m_keyboardVisual = nullptr;
    Gtk::ColorButton* m_selectedKeyColor = nullptr;
    Gtk::Label* m_selectedKeyLabel = nullptr;
    Gtk::Button* m_applyPerKeyBtn = nullptr;
    
    // Presets
    Gtk::ComboBoxText* m_presetCombo = nullptr;
    Gtk::Button* m_loadPresetBtn = nullptr;
    Gtk::Button* m_savePresetBtn = nullptr;
    
    // Lightbar
    Gtk::Box* m_lightbarBox = nullptr;
    Gtk::Switch* m_lightbarSwitch = nullptr;
    Gtk::ColorButton* m_lightbarColorBtn = nullptr;
    
    // Per-key state
    KeyColorMap m_keyColors;
    KeyCode m_selectedKey = KeyCode::KEY_ESC;
    bool m_perKeyMode = false;
};

} // namespace revolt::gui
