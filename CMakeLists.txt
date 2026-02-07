cmake_minimum_required(VERSION 3.16)
project(revolt-control VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Options
option(BUILD_GUI "Build GUI application" ON)
option(BUILD_CLI "Build CLI application" ON)
option(BUILD_TESTS "Build tests" OFF)

# Find required packages
find_package(PkgConfig REQUIRED)

if(BUILD_GUI)
    pkg_check_modules(GTK4 REQUIRED gtk4)
    pkg_check_modules(GTKMM REQUIRED gtkmm-4.0)
endif()

pkg_check_modules(JSON REQUIRED nlohmann_json)

# Include directories
include_directories(
    ${CMAKE_SOURCE_DIR}/include
    ${GTK4_INCLUDE_DIRS}
    ${GTKMM_INCLUDE_DIRS}
)

# Link directories
link_directories(
    ${GTK4_LIBRARY_DIRS}
    ${GTKMM_LIBRARY_DIRS}
)

# Core library sources
set(CORE_SOURCES
    src/core/ec_controller.cpp
    src/core/fan_control.cpp
    src/core/power_control.cpp
    src/core/keyboard_rgb.cpp
    src/core/config_manager.cpp
)

set(DRIVER_SOURCES
    src/drivers/clevo_ec.cpp
    src/drivers/acpi_call.cpp
    src/drivers/hidraw_keyboard.cpp
)

# Create core library
add_library(revolt-core STATIC
    ${CORE_SOURCES}
    ${DRIVER_SOURCES}
)

target_include_directories(revolt-core PUBLIC
    ${CMAKE_SOURCE_DIR}/include
)

# CLI Application
if(BUILD_CLI)
    add_executable(revolt-control
        src/main_cli.cpp
    )
    
    target_link_libraries(revolt-control
        revolt-core
    )
    
    install(TARGETS revolt-control DESTINATION bin)
endif()

# GUI Application
if(BUILD_GUI)
    set(GUI_SOURCES
        src/gui/main_window.cpp
        src/gui/fan_page.cpp
        src/gui/power_page.cpp
        src/gui/keyboard_page.cpp
    )
    
    add_executable(revolt-control-gui
        src/main_gui.cpp
        ${GUI_SOURCES}
    )
    
    target_link_libraries(revolt-control-gui
        revolt-core
        ${GTK4_LIBRARIES}
        ${GTKMM_LIBRARIES}
    )
    
    target_compile_options(revolt-control-gui PRIVATE
        ${GTK4_CFLAGS_OTHER}
        ${GTKMM_CFLAGS_OTHER}
    )
    
    install(TARGETS revolt-control-gui DESTINATION bin)
endif()

# Tests
if(BUILD_TESTS)
    enable_testing()
    find_package(GTest REQUIRED)
    
    add_executable(revolt-tests
        tests/test_ec_controller.cpp
        tests/test_fan_control.cpp
    )
    
    target_link_libraries(revolt-tests
        revolt-core
        GTest::GTest
        GTest::Main
    )
    
    add_test(NAME revolt-tests COMMAND revolt-tests)
endif()

# Install configuration files
install(DIRECTORY profiles/ DESTINATION share/revolt-control/profiles)
install(FILES scripts/revolt-control.service DESTINATION lib/systemd/system)
install(FILES scripts/99-revolt-control.rules DESTINATION lib/udev/rules.d)

# Desktop file, icon, and resources
if(BUILD_GUI)
    install(FILES resources/revolt-control.desktop DESTINATION share/applications)
    install(FILES resources/revolt-control.svg DESTINATION share/icons/hicolor/scalable/apps)
    install(FILES resources/style.css DESTINATION share/revolt-control)
    install(FILES resources/org.revolt.control.policy DESTINATION share/polkit-1/actions)
endif()
