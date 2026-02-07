/**
 * Keyboard RGB Page implementation with per-key visual control
 */

#include "revolt/gui/keyboard_page.hpp"
#include "revolt/gui/main_window.hpp"
#include <cmath>

namespace revolt::gui {

KeyboardPage::KeyboardPage(MainWindow& parent)
    : Gtk::Box(Gtk::Orientation::VERTICAL, 10)
    , m_parent(parent) {
    
    set_margin(15);
    setupUI();
}

void KeyboardPage::setupUI() {
    setupKeyboardToggle();
    setupBrightnessControl();
    setupZoneColors();
    setupEffectSelector();
    setupPerKeySection();
    setupLightbarSection();
}

void KeyboardPage::setupKeyboardToggle() {
    auto topBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 15);
    topBox->set_margin_bottom(10);
    append(*topBox);
    
    auto icon = Gtk::make_managed<Gtk::Image>();
    icon->set_from_icon_name("input-keyboard-symbolic");
    icon->set_pixel_size(32);
    topBox->append(*icon);
    
    auto label = Gtk::make_managed<Gtk::Label>();
    label->set_markup("<b>Keyboard Backlight</b>");
    label->set_hexpand(true);
    label->set_halign(Gtk::Align::START);
    topBox->append(*label);
    
    m_keyboardSwitch = Gtk::make_managed<Gtk::Switch>();
    m_keyboardSwitch->set_active(true);
    m_keyboardSwitch->signal_state_set().connect(
        [this](bool state) {
            onKeyboardToggled();
            return false;
        }, false
    );
    topBox->append(*m_keyboardSwitch);
}

void KeyboardPage::setupBrightnessControl() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Brightness");
    append(*frame);
    
    auto box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    box->set_margin(15);
    frame->set_child(*box);
    
    auto iconLow = Gtk::make_managed<Gtk::Image>();
    iconLow->set_from_icon_name("display-brightness-symbolic");
    iconLow->set_pixel_size(16);
    box->append(*iconLow);
    
    m_brightnessScale = Gtk::make_managed<Gtk::Scale>(Gtk::Orientation::HORIZONTAL);
    m_brightnessScale->set_range(0, 100);
    m_brightnessScale->set_value(80);
    m_brightnessScale->set_hexpand(true);
    m_brightnessScale->add_mark(0, Gtk::PositionType::BOTTOM, "");
    m_brightnessScale->add_mark(50, Gtk::PositionType::BOTTOM, "");
    m_brightnessScale->add_mark(100, Gtk::PositionType::BOTTOM, "");
    m_brightnessScale->signal_value_changed().connect(
        sigc::mem_fun(*this, &KeyboardPage::onBrightnessChanged)
    );
    box->append(*m_brightnessScale);
    
    m_brightnessLabel = Gtk::make_managed<Gtk::Label>("80%");
    m_brightnessLabel->set_size_request(50, -1);
    box->append(*m_brightnessLabel);
}

void KeyboardPage::setupZoneColors() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Zone Colors");
    append(*frame);
    
    m_zonesBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 20);
    m_zonesBox->set_margin(15);
    m_zonesBox->set_halign(Gtk::Align::CENTER);
    frame->set_child(*m_zonesBox);
    
    const char* zoneNames[] = {"Left", "Center-Left", "Center-Right", "Right"};
    Gdk::RGBA defaultColors[] = {
        Gdk::RGBA("red"),
        Gdk::RGBA("green"),
        Gdk::RGBA("blue"),
        Gdk::RGBA("purple")
    };
    
    for (int i = 0; i < 4; i++) {
        auto zoneBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 8);
        
        auto label = Gtk::make_managed<Gtk::Label>(zoneNames[i]);
        zoneBox->append(*label);
        
        auto colorBtn = Gtk::make_managed<Gtk::ColorButton>();
        colorBtn->set_rgba(defaultColors[i]);
        colorBtn->set_size_request(60, 40);
        colorBtn->set_title(std::string("Zone ") + std::to_string(i + 1) + " Color");
        
        int zone = i;
        colorBtn->signal_color_set().connect([this, zone]() {
            onZoneColorChanged(zone);
        });
        
        m_zoneColorButtons.push_back(colorBtn);
        zoneBox->append(*colorBtn);
        
        m_zonesBox->append(*zoneBox);
    }
}

void KeyboardPage::setupEffectSelector() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Effects");
    append(*frame);
    
    auto box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 20);
    box->set_margin(15);
    frame->set_child(*box);
    
    // Effect dropdown
    auto effectBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    effectBox->append(*Gtk::make_managed<Gtk::Label>("Effect:"));
    
    m_effectCombo = Gtk::make_managed<Gtk::ComboBoxText>();
    m_effectCombo->append("static", "Static");
    m_effectCombo->append("breathing", "Breathing");
    m_effectCombo->append("wave", "Wave");
    m_effectCombo->append("rainbow", "Rainbow");
    m_effectCombo->append("flash", "Flash");
    m_effectCombo->append("reactive", "Reactive");
    m_effectCombo->set_active_id("static");
    m_effectCombo->signal_changed().connect(
        sigc::mem_fun(*this, &KeyboardPage::onEffectChanged)
    );
    effectBox->append(*m_effectCombo);
    box->append(*effectBox);
    
    // Speed slider
    auto speedBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    speedBox->append(*Gtk::make_managed<Gtk::Label>("Speed:"));
    
    m_speedScale = Gtk::make_managed<Gtk::Scale>(Gtk::Orientation::HORIZONTAL);
    m_speedScale->set_range(1, 10);
    m_speedScale->set_value(5);
    m_speedScale->set_digits(0);
    m_speedScale->set_size_request(150, -1);
    m_speedScale->signal_value_changed().connect(
        sigc::mem_fun(*this, &KeyboardPage::onSpeedChanged)
    );
    speedBox->append(*m_speedScale);
    box->append(*speedBox);
}

void KeyboardPage::setupPerKeySection() {
    m_perKeyExpander = Gtk::make_managed<Gtk::Expander>("Per-Key RGB Control");
    append(*m_perKeyExpander);
    
    auto perKeyBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::VERTICAL, 15);
    perKeyBox->set_margin(10);
    m_perKeyExpander->set_child(*perKeyBox);
    
    // Keyboard visual
    setupKeyboardVisual();
    perKeyBox->append(*m_keyboardVisual);
    
    // Controls below keyboard
    auto controlsBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 20);
    controlsBox->set_halign(Gtk::Align::CENTER);
    perKeyBox->append(*controlsBox);
    
    // Selected key info
    auto selectedBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    selectedBox->append(*Gtk::make_managed<Gtk::Label>("Selected:"));
    m_selectedKeyLabel = Gtk::make_managed<Gtk::Label>("ESC");
    m_selectedKeyLabel->add_css_class("key-label");
    selectedBox->append(*m_selectedKeyLabel);
    controlsBox->append(*selectedBox);
    
    // Color picker for selected key
    m_selectedKeyColor = Gtk::make_managed<Gtk::ColorButton>();
    m_selectedKeyColor->set_rgba(Gdk::RGBA("white"));
    m_selectedKeyColor->set_title("Key Color");
    m_selectedKeyColor->signal_color_set().connect([this]() {
        auto rgba = m_selectedKeyColor->get_rgba();
        RGBColor color(
            static_cast<uint8_t>(rgba.get_red() * 255),
            static_cast<uint8_t>(rgba.get_green() * 255),
            static_cast<uint8_t>(rgba.get_blue() * 255)
        );
        m_keyColors.setKeyColor(m_selectedKey, color);
        m_keyboardVisual->queue_draw();
    });
    controlsBox->append(*m_selectedKeyColor);
    
    // Apply button
    m_applyPerKeyBtn = Gtk::make_managed<Gtk::Button>("Apply");
    m_applyPerKeyBtn->add_css_class("suggested-action");
    m_applyPerKeyBtn->signal_clicked().connect(
        sigc::mem_fun(*this, &KeyboardPage::onApplyPerKey)
    );
    controlsBox->append(*m_applyPerKeyBtn);
    
    // Preset buttons
    setupPresetButtons();
    perKeyBox->append(*m_presetCombo);
    
    // Quick color buttons row
    auto quickBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    quickBox->set_halign(Gtk::Align::CENTER);
    
    struct QuickAction {
        const char* label;
        std::function<void()> action;
    };
    
    std::vector<QuickAction> quickActions = {
        {"All Off", [this]() { m_keyColors.setAllKeys(RGBColor(0, 0, 0)); m_keyboardVisual->queue_draw(); }},
        {"All White", [this]() { m_keyColors.setAllKeys(RGBColor(255, 255, 255)); m_keyboardVisual->queue_draw(); }},
        {"WASD Red", [this]() { m_keyColors.setWASD(RGBColor(255, 0, 0)); m_keyboardVisual->queue_draw(); }},
        {"Arrows Green", [this]() { m_keyColors.setArrows(RGBColor(0, 255, 0)); m_keyboardVisual->queue_draw(); }},
        {"Rainbow", [this]() { m_keyColors.applyRainbow(); m_keyboardVisual->queue_draw(); }},
        {"Gaming", [this]() { m_keyColors.applyGamingHighlight(); m_keyboardVisual->queue_draw(); }},
    };
    
    for (const auto& qa : quickActions) {
        auto btn = Gtk::make_managed<Gtk::Button>(qa.label);
        btn->signal_clicked().connect(qa.action);
        quickBox->append(*btn);
    }
    
    perKeyBox->append(*quickBox);
}

void KeyboardPage::setupKeyboardVisual() {
    m_keyboardVisual = Gtk::make_managed<Gtk::DrawingArea>();
    m_keyboardVisual->set_size_request(800, 280);
    m_keyboardVisual->set_halign(Gtk::Align::CENTER);
    
    m_keyboardVisual->set_draw_func(
        sigc::mem_fun(*this, &KeyboardPage::drawKeyboard)
    );
    
    // Handle clicks
    auto clickCtrl = Gtk::GestureClick::create();
    clickCtrl->signal_pressed().connect([this](int n, double x, double y) {
        // Calculate which key was clicked based on position
        // This is a simplified version - you'd need proper key position mapping
        
        double keyWidth = 45;
        double keyHeight = 45;
        double startX = 10;
        double startY = 10;
        
        // Simple grid-based detection (would need proper layout)
        int col = static_cast<int>((x - startX) / keyWidth);
        int row = static_cast<int>((y - startY) / (keyHeight + 5));
        
        // Map row/col to key code (simplified)
        // Row 0: ESC, F1-F12
        // Row 1: `, 1-0, -, =, Backspace
        // etc.
        
        KeyCode clickedKey = KeyCode::KEY_ESC;
        
        if (row == 0) {
            if (col == 0) clickedKey = KeyCode::KEY_ESC;
            else if (col >= 2 && col <= 13) {
                clickedKey = static_cast<KeyCode>(static_cast<int>(KeyCode::KEY_F1) + (col - 2));
            }
        } else if (row == 1) {
            if (col == 0) clickedKey = KeyCode::KEY_GRAVE;
            else if (col >= 1 && col <= 10) {
                clickedKey = static_cast<KeyCode>(static_cast<int>(KeyCode::KEY_1) + (col - 1));
            }
        } else if (row == 2) {
            if (col == 0) clickedKey = KeyCode::KEY_TAB;
            else if (col >= 1 && col <= 10) {
                KeyCode letters[] = {KeyCode::KEY_Q, KeyCode::KEY_W, KeyCode::KEY_E, 
                                     KeyCode::KEY_R, KeyCode::KEY_T, KeyCode::KEY_Y,
                                     KeyCode::KEY_U, KeyCode::KEY_I, KeyCode::KEY_O, KeyCode::KEY_P};
                if (col - 1 < 10) clickedKey = letters[col - 1];
            }
        } else if (row == 3) {
            if (col == 0) clickedKey = KeyCode::KEY_CAPS;
            else if (col >= 1 && col <= 9) {
                KeyCode letters[] = {KeyCode::KEY_A, KeyCode::KEY_S, KeyCode::KEY_D, 
                                     KeyCode::KEY_F, KeyCode::KEY_G, KeyCode::KEY_H,
                                     KeyCode::KEY_J, KeyCode::KEY_K, KeyCode::KEY_L};
                if (col - 1 < 9) clickedKey = letters[col - 1];
            }
        } else if (row == 4) {
            if (col == 0) clickedKey = KeyCode::KEY_LSHIFT;
            else if (col >= 1 && col <= 7) {
                KeyCode letters[] = {KeyCode::KEY_Z, KeyCode::KEY_X, KeyCode::KEY_C, 
                                     KeyCode::KEY_V, KeyCode::KEY_B, KeyCode::KEY_N, KeyCode::KEY_M};
                if (col - 1 < 7) clickedKey = letters[col - 1];
            }
        } else if (row == 5) {
            if (col == 0) clickedKey = KeyCode::KEY_LCTRL;
            else if (col == 1) clickedKey = KeyCode::KEY_LMETA;
            else if (col == 2) clickedKey = KeyCode::KEY_LALT;
            else if (col >= 3 && col <= 8) clickedKey = KeyCode::KEY_SPACE;
        }
        
        onKeyClicked(clickedKey);
    });
    m_keyboardVisual->add_controller(clickCtrl);
    
    // Initialize with some colors
    m_keyColors.setAllKeys(RGBColor(50, 50, 80));
}

void KeyboardPage::setupPresetButtons() {
    auto box = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 10);
    box->set_halign(Gtk::Align::CENTER);
    
    box->append(*Gtk::make_managed<Gtk::Label>("Preset:"));
    
    m_presetCombo = Gtk::make_managed<Gtk::ComboBoxText>();
    m_presetCombo->append("gaming", "Gaming");
    m_presetCombo->append("rainbow", "Rainbow");
    m_presetCombo->append("custom", "Custom...");
    box->append(*m_presetCombo);
    
    m_loadPresetBtn = Gtk::make_managed<Gtk::Button>("Load");
    m_loadPresetBtn->signal_clicked().connect(
        sigc::mem_fun(*this, &KeyboardPage::onLoadPreset)
    );
    box->append(*m_loadPresetBtn);
    
    m_savePresetBtn = Gtk::make_managed<Gtk::Button>("Save");
    m_savePresetBtn->signal_clicked().connect(
        sigc::mem_fun(*this, &KeyboardPage::onSavePreset)
    );
    box->append(*m_savePresetBtn);
}

void KeyboardPage::setupLightbarSection() {
    auto frame = Gtk::make_managed<Gtk::Frame>("Light Bar");
    append(*frame);
    
    m_lightbarBox = Gtk::make_managed<Gtk::Box>(Gtk::Orientation::HORIZONTAL, 15);
    m_lightbarBox->set_margin(15);
    frame->set_child(*m_lightbarBox);
    
    m_lightbarBox->append(*Gtk::make_managed<Gtk::Label>("Enable:"));
    
    m_lightbarSwitch = Gtk::make_managed<Gtk::Switch>();
    m_lightbarSwitch->set_active(true);
    m_lightbarSwitch->signal_state_set().connect(
        [this](bool state) {
            onLightbarToggled();
            return false;
        }, false
    );
    m_lightbarBox->append(*m_lightbarSwitch);
    
    auto sep = Gtk::make_managed<Gtk::Separator>(Gtk::Orientation::VERTICAL);
    m_lightbarBox->append(*sep);
    
    m_lightbarBox->append(*Gtk::make_managed<Gtk::Label>("Color:"));
    
    m_lightbarColorBtn = Gtk::make_managed<Gtk::ColorButton>();
    m_lightbarColorBtn->set_rgba(Gdk::RGBA("cyan"));
    m_lightbarColorBtn->signal_color_set().connect(
        sigc::mem_fun(*this, &KeyboardPage::onLightbarColorChanged)
    );
    m_lightbarBox->append(*m_lightbarColorBtn);
}

void KeyboardPage::refresh() {
    // Refresh state from hardware
}

void KeyboardPage::drawKeyboard(const Cairo::RefPtr<Cairo::Context>& cr, 
                                 int width, int height) {
    // Background
    cr->set_source_rgb(0.1, 0.1, 0.12);
    cr->rectangle(0, 0, width, height);
    cr->fill();
    
    // Key dimensions
    const double keyW = 42;
    const double keyH = 42;
    const double gap = 4;
    const double startX = 10;
    const double startY = 10;
    
    // Row 0: Function keys
    double x = startX, y = startY;
    drawKey(cr, KeyCode::KEY_ESC, x, y, keyW, keyH);
    x += keyW + gap + 20; // Extra gap after ESC
    
    for (int i = 0; i < 12; i++) {
        if (i == 4 || i == 8) x += 15; // Gaps between F-key groups
        drawKey(cr, static_cast<KeyCode>(static_cast<int>(KeyCode::KEY_F1) + i), x, y, keyW, keyH);
        x += keyW + gap;
    }
    
    // Row 1: Number row
    x = startX;
    y += keyH + gap;
    drawKey(cr, KeyCode::KEY_GRAVE, x, y, keyW, keyH);
    x += keyW + gap;
    
    for (int i = 0; i < 10; i++) {
        drawKey(cr, static_cast<KeyCode>(static_cast<int>(KeyCode::KEY_1) + i), x, y, keyW, keyH);
        x += keyW + gap;
    }
    drawKey(cr, KeyCode::KEY_MINUS, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_EQUAL, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_BACKSPACE, x, y, keyW * 2, keyH);
    
    // Row 2: QWERTY
    x = startX;
    y += keyH + gap;
    drawKey(cr, KeyCode::KEY_TAB, x, y, keyW * 1.5, keyH);
    x += keyW * 1.5 + gap;
    
    KeyCode qwertyRow[] = {KeyCode::KEY_Q, KeyCode::KEY_W, KeyCode::KEY_E, KeyCode::KEY_R,
                           KeyCode::KEY_T, KeyCode::KEY_Y, KeyCode::KEY_U, KeyCode::KEY_I,
                           KeyCode::KEY_O, KeyCode::KEY_P};
    for (auto key : qwertyRow) {
        drawKey(cr, key, x, y, keyW, keyH);
        x += keyW + gap;
    }
    drawKey(cr, KeyCode::KEY_LBRACKET, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_RBRACKET, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_BACKSLASH, x, y, keyW * 1.5, keyH);
    
    // Row 3: Home row
    x = startX;
    y += keyH + gap;
    drawKey(cr, KeyCode::KEY_CAPS, x, y, keyW * 1.75, keyH);
    x += keyW * 1.75 + gap;
    
    KeyCode homeRow[] = {KeyCode::KEY_A, KeyCode::KEY_S, KeyCode::KEY_D, KeyCode::KEY_F,
                         KeyCode::KEY_G, KeyCode::KEY_H, KeyCode::KEY_J, KeyCode::KEY_K, KeyCode::KEY_L};
    for (auto key : homeRow) {
        drawKey(cr, key, x, y, keyW, keyH);
        x += keyW + gap;
    }
    drawKey(cr, KeyCode::KEY_SEMICOLON, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_APOSTROPHE, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_ENTER, x, y, keyW * 2.25, keyH);
    
    // Row 4: Bottom letter row
    x = startX;
    y += keyH + gap;
    drawKey(cr, KeyCode::KEY_LSHIFT, x, y, keyW * 2.25, keyH);
    x += keyW * 2.25 + gap;
    
    KeyCode bottomRow[] = {KeyCode::KEY_Z, KeyCode::KEY_X, KeyCode::KEY_C, KeyCode::KEY_V,
                           KeyCode::KEY_B, KeyCode::KEY_N, KeyCode::KEY_M};
    for (auto key : bottomRow) {
        drawKey(cr, key, x, y, keyW, keyH);
        x += keyW + gap;
    }
    drawKey(cr, KeyCode::KEY_COMMA, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_DOT, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_SLASH, x, y, keyW, keyH); x += keyW + gap;
    drawKey(cr, KeyCode::KEY_RSHIFT, x, y, keyW * 2.75, keyH);
    
    // Row 5: Control row
    x = startX;
    y += keyH + gap;
    drawKey(cr, KeyCode::KEY_LCTRL, x, y, keyW * 1.25, keyH);
    x += keyW * 1.25 + gap;
    drawKey(cr, KeyCode::KEY_LMETA, x, y, keyW * 1.25, keyH);
    x += keyW * 1.25 + gap;
    drawKey(cr, KeyCode::KEY_LALT, x, y, keyW * 1.25, keyH);
    x += keyW * 1.25 + gap;
    drawKey(cr, KeyCode::KEY_SPACE, x, y, keyW * 6.25, keyH);
    x += keyW * 6.25 + gap;
    drawKey(cr, KeyCode::KEY_RALT, x, y, keyW * 1.25, keyH);
    x += keyW * 1.25 + gap;
    drawKey(cr, KeyCode::KEY_FN, x, y, keyW * 1.25, keyH);
    x += keyW * 1.25 + gap;
    drawKey(cr, KeyCode::KEY_MENU, x, y, keyW * 1.25, keyH);
    x += keyW * 1.25 + gap;
    drawKey(cr, KeyCode::KEY_RCTRL, x, y, keyW * 1.25, keyH);
    
    // Arrow keys (offset to the right)
    double arrowX = startX + keyW * 14 + gap * 14;
    double arrowY = y - keyH - gap;
    drawKey(cr, KeyCode::KEY_UP, arrowX + keyW + gap, arrowY, keyW, keyH);
    arrowY += keyH + gap;
    drawKey(cr, KeyCode::KEY_LEFT, arrowX, arrowY, keyW, keyH);
    drawKey(cr, KeyCode::KEY_DOWN, arrowX + keyW + gap, arrowY, keyW, keyH);
    drawKey(cr, KeyCode::KEY_RIGHT, arrowX + (keyW + gap) * 2, arrowY, keyW, keyH);
}

void KeyboardPage::drawKey(const Cairo::RefPtr<Cairo::Context>& cr,
                            KeyCode key, double x, double y, double w, double h) {
    // Get key color
    RGBColor color = m_keyColors.getKeyColor(key);
    
    // Key background with color
    cr->set_source_rgb(color.r / 255.0, color.g / 255.0, color.b / 255.0);
    
    // Rounded rectangle
    double radius = 4;
    cr->begin_new_sub_path();
    cr->arc(x + w - radius, y + radius, radius, -M_PI / 2, 0);
    cr->arc(x + w - radius, y + h - radius, radius, 0, M_PI / 2);
    cr->arc(x + radius, y + h - radius, radius, M_PI / 2, M_PI);
    cr->arc(x + radius, y + radius, radius, M_PI, 3 * M_PI / 2);
    cr->close_path();
    cr->fill();
    
    // Border
    bool isSelected = (key == m_selectedKey);
    if (isSelected) {
        cr->set_source_rgb(1.0, 1.0, 0.0); // Yellow for selected
        cr->set_line_width(3);
    } else {
        cr->set_source_rgb(0.3, 0.3, 0.35);
        cr->set_line_width(1);
    }
    
    cr->begin_new_sub_path();
    cr->arc(x + w - radius, y + radius, radius, -M_PI / 2, 0);
    cr->arc(x + w - radius, y + h - radius, radius, 0, M_PI / 2);
    cr->arc(x + radius, y + h - radius, radius, M_PI / 2, M_PI);
    cr->arc(x + radius, y + radius, radius, M_PI, 3 * M_PI / 2);
    cr->close_path();
    cr->stroke();
    
    // Key label
    const char* keyName = getKeyName(key);
    
    // Calculate contrast color for text
    float luminance = (0.299 * color.r + 0.587 * color.g + 0.114 * color.b) / 255.0;
    if (luminance > 0.5) {
        cr->set_source_rgb(0, 0, 0);
    } else {
        cr->set_source_rgb(1, 1, 1);
    }
    
    // Draw text centered
    cr->select_font_face("Sans", Cairo::ToyFontFace::Slant::NORMAL, 
                          Cairo::ToyFontFace::Weight::BOLD);
    cr->set_font_size(10);
    
    Cairo::TextExtents extents;
    cr->get_text_extents(keyName, extents);
    
    double textX = x + (w - extents.width) / 2;
    double textY = y + (h + extents.height) / 2;
    
    cr->move_to(textX, textY);
    cr->show_text(keyName);
}

void KeyboardPage::onKeyboardToggled() {
    bool enabled = m_keyboardSwitch->get_active();
    m_parent.getKeyboard().setEnabled(enabled);
}

void KeyboardPage::onBrightnessChanged() {
    int brightness = static_cast<int>(m_brightnessScale->get_value());
    m_brightnessLabel->set_text(std::to_string(brightness) + "%");
    m_parent.getKeyboard().setBrightness(brightness);
}

void KeyboardPage::onZoneColorChanged(int zone) {
    auto rgba = m_zoneColorButtons[zone]->get_rgba();
    RGBColor color(
        static_cast<uint8_t>(rgba.get_red() * 255),
        static_cast<uint8_t>(rgba.get_green() * 255),
        static_cast<uint8_t>(rgba.get_blue() * 255)
    );
    m_parent.getKeyboard().setZoneColor(zone, color);
}

void KeyboardPage::onEffectChanged() {
    auto effectId = m_effectCombo->get_active_id();
    
    KeyboardEffect effect = KeyboardEffect::Static;
    if (effectId == "breathing") effect = KeyboardEffect::Breathing;
    else if (effectId == "wave") effect = KeyboardEffect::Wave;
    else if (effectId == "rainbow") effect = KeyboardEffect::Rainbow;
    else if (effectId == "flash") effect = KeyboardEffect::Flash;
    else if (effectId == "reactive") effect = KeyboardEffect::Reactive;
    
    m_parent.getKeyboard().setEffect(effect);
}

void KeyboardPage::onSpeedChanged() {
    int speed = static_cast<int>(m_speedScale->get_value());
    m_parent.getKeyboard().setEffectSpeed(speed);
}

void KeyboardPage::onKeyClicked(KeyCode key) {
    m_selectedKey = key;
    m_selectedKeyLabel->set_text(getKeyName(key));
    
    // Update color picker to show current color
    RGBColor color = m_keyColors.getKeyColor(key);
    Gdk::RGBA rgba;
    rgba.set_red(color.r / 255.0);
    rgba.set_green(color.g / 255.0);
    rgba.set_blue(color.b / 255.0);
    rgba.set_alpha(1.0);
    m_selectedKeyColor->set_rgba(rgba);
    
    // Redraw to show selection
    m_keyboardVisual->queue_draw();
}

void KeyboardPage::onApplyPerKey() {
    if (m_parent.getKeyboard().hasPerKeyRGB()) {
        m_parent.getKeyboard().setAllKeys(m_keyColors);
        m_parent.getKeyboard().applyKeyColors();
    }
}

void KeyboardPage::onLoadPreset() {
    auto presetId = m_presetCombo->get_active_id();
    
    if (presetId == "gaming") {
        m_keyColors.applyGamingHighlight();
    } else if (presetId == "rainbow") {
        m_keyColors.applyRainbow();
    } else {
        // Custom - show file chooser
        auto dialog = Gtk::FileDialog::create();
        dialog->set_title("Load Preset");
        
        auto filter = Gtk::FileFilter::create();
        filter->set_name("Per-key config files");
        filter->add_pattern("*.txt");
        
        auto filters = Gio::ListStore<Gtk::FileFilter>::create();
        filters->append(filter);
        dialog->set_filters(filters);
        
        dialog->open(*dynamic_cast<Gtk::Window*>(get_root()), 
            [this](Glib::RefPtr<Gio::AsyncResult>& result) {
                // Handle file selection
            }
        );
    }
    
    m_keyboardVisual->queue_draw();
}

void KeyboardPage::onSavePreset() {
    auto dialog = Gtk::FileDialog::create();
    dialog->set_title("Save Preset");
    
    dialog->save(*dynamic_cast<Gtk::Window*>(get_root()),
        [this](Glib::RefPtr<Gio::AsyncResult>& result) {
            // Handle save
        }
    );
}

void KeyboardPage::onLightbarToggled() {
    bool enabled = m_lightbarSwitch->get_active();
    m_parent.getKeyboard().setLightbarEnabled(enabled);
}

void KeyboardPage::onLightbarColorChanged() {
    auto rgba = m_lightbarColorBtn->get_rgba();
    RGBColor color(
        static_cast<uint8_t>(rgba.get_red() * 255),
        static_cast<uint8_t>(rgba.get_green() * 255),
        static_cast<uint8_t>(rgba.get_blue() * 255)
    );
    m_parent.getKeyboard().setLightbarColor(color);
}

} // namespace revolt::gui
