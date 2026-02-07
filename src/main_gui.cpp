/**
 * Revolt Control Center for Linux - GTK4 GUI Application
 * 
 * Graphical interface for controlling PcCom Revolt laptop hardware
 */

#include "revolt/gui/main_window.hpp"
#include <iostream>
#include <locale>

int main(int argc, char* argv[]) {
    // Check for root privileges
    if (getuid() != 0) {
        std::cerr << "Error: This program requires root privileges.\n";
        std::cerr << "Run with: sudo " << argv[0] << "\n";
        return 1;
    }
    
    // Set locale for proper translations
    std::locale::global(std::locale(""));
    
    // Create and run application
    auto app = revolt::gui::RevoltApplication::create();
    return app->run(argc, argv);
}
