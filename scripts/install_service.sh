#!/bin/bash
# Revolt Control Center - Installation Script

set -e

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PROJECT_DIR="$(dirname "$SCRIPT_DIR")"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

echo -e "${GREEN}Revolt Control Center Installation${NC}"
echo "===================================="

# Check root
if [ "$EUID" -ne 0 ]; then
    echo -e "${RED}Error: This script must be run as root${NC}"
    echo "Usage: sudo $0"
    exit 1
fi

# Check if built
if [ ! -f "$PROJECT_DIR/build/revolt-control" ]; then
    echo -e "${YELLOW}Building project first...${NC}"
    mkdir -p "$PROJECT_DIR/build"
    cd "$PROJECT_DIR/build"
    cmake ..
    make -j$(nproc)
fi

echo ""
echo "1. Installing binaries..."
install -m 755 "$PROJECT_DIR/build/revolt-control" /usr/local/bin/
if [ -f "$PROJECT_DIR/build/revolt-control-gui" ]; then
    install -m 755 "$PROJECT_DIR/build/revolt-control-gui" /usr/local/bin/
fi

echo "2. Installing profiles..."
mkdir -p /usr/share/revolt-control/profiles
cp -r "$PROJECT_DIR/profiles/"*.json /usr/share/revolt-control/profiles/ 2>/dev/null || true
cp -r "$PROJECT_DIR/profiles/"*.txt /usr/share/revolt-control/profiles/ 2>/dev/null || true

echo "   Installing resources..."
cp "$PROJECT_DIR/resources/style.css" /usr/share/revolt-control/ 2>/dev/null || true

echo "   Installing desktop file and icon..."
if [ -f "$PROJECT_DIR/resources/revolt-control.desktop" ]; then
    install -m 644 "$PROJECT_DIR/resources/revolt-control.desktop" /usr/share/applications/
fi
if [ -f "$PROJECT_DIR/resources/revolt-control.svg" ]; then
    mkdir -p /usr/share/icons/hicolor/scalable/apps
    install -m 644 "$PROJECT_DIR/resources/revolt-control.svg" /usr/share/icons/hicolor/scalable/apps/
fi

echo "   Installing polkit policy..."
if [ -f "$PROJECT_DIR/resources/org.revolt.control.policy" ]; then
    install -m 644 "$PROJECT_DIR/resources/org.revolt.control.policy" /usr/share/polkit-1/actions/
fi

echo "3. Installing systemd service..."
cat > /etc/systemd/system/revolt-control.service << 'EOF'
[Unit]
Description=Revolt Control Center Daemon
After=multi-user.target

[Service]
Type=simple
ExecStart=/usr/local/bin/revolt-control daemon
Restart=on-failure
RestartSec=5

[Install]
WantedBy=multi-user.target
EOF

echo "4. Installing udev rules..."
cat > /etc/udev/rules.d/99-revolt-control.rules << 'EOF'
# Revolt Control Center - EC Access
KERNEL=="ec[0-9]*", SUBSYSTEM=="pnp", MODE="0666"

# HID Keyboard access
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="1044", MODE="0666"
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="048d", MODE="0666"
SUBSYSTEM=="hidraw", ATTRS{idVendor}=="1a2c", MODE="0666"
EOF

echo "5. Loading kernel modules..."
modprobe ec_sys write_support=1 2>/dev/null || true

# Create module loading config
cat > /etc/modules-load.d/revolt-control.conf << 'EOF'
ec_sys
EOF

cat > /etc/modprobe.d/revolt-control.conf << 'EOF'
options ec_sys write_support=1
EOF

echo "6. Reloading systemd and udev..."
systemctl daemon-reload
udevadm control --reload-rules
udevadm trigger

echo ""
echo -e "${GREEN}Installation complete!${NC}"
echo ""
echo "Usage:"
echo "  - Run CLI: revolt-control status"
echo "  - Run GUI: revolt-control-gui"
echo "  - Enable service: sudo systemctl enable revolt-control"
echo "  - Start service: sudo systemctl start revolt-control"
echo ""
echo "Note: You may need to reboot for module changes to take effect."
