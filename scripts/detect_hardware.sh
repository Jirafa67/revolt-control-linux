#!/bin/bash
# Revolt Control Center - Hardware Detection Script

echo "=== Revolt Control Hardware Detection ==="
echo ""

# System info
echo "System Information:"
echo "-------------------"
if [ -f /sys/class/dmi/id/product_name ]; then
    echo "Product: $(cat /sys/class/dmi/id/product_name)"
fi
if [ -f /sys/class/dmi/id/product_version ]; then
    echo "Version: $(cat /sys/class/dmi/id/product_version)"
fi
if [ -f /sys/class/dmi/id/bios_version ]; then
    echo "BIOS: $(cat /sys/class/dmi/id/bios_version)"
fi
if [ -f /sys/class/dmi/id/board_vendor ]; then
    echo "Board: $(cat /sys/class/dmi/id/board_vendor) $(cat /sys/class/dmi/id/board_name 2>/dev/null)"
fi
echo ""

# EC access
echo "EC Access:"
echo "----------"
if [ -f /sys/kernel/debug/ec/ec0/io ]; then
    echo "✓ EC sysfs available at /sys/kernel/debug/ec/ec0/io"
else
    echo "✗ EC sysfs not available"
    echo "  Try: sudo modprobe ec_sys write_support=1"
fi

if [ -c /proc/acpi/call ]; then
    echo "✓ acpi_call module available"
else
    echo "✗ acpi_call not available (optional)"
fi
echo ""

# Keyboard detection
echo "HID Devices (potential RGB keyboards):"
echo "---------------------------------------"
for hidraw in /dev/hidraw*; do
    if [ -c "$hidraw" ]; then
        info=$(udevadm info --query=property "$hidraw" 2>/dev/null)
        vid=$(echo "$info" | grep "ID_VENDOR_ID=" | cut -d= -f2)
        pid=$(echo "$info" | grep "ID_MODEL_ID=" | cut -d= -f2)
        name=$(echo "$info" | grep "ID_MODEL=" | cut -d= -f2)
        
        # Check for known keyboard VIDs
        case "$vid" in
            1044|048d|1a2c)
                echo "✓ $hidraw: $name (VID:$vid PID:$pid) - Likely RGB keyboard"
                ;;
        esac
    fi
done
echo ""

# Temperature sensors
echo "Temperature Sensors:"
echo "--------------------"
for hwmon in /sys/class/hwmon/hwmon*; do
    name=$(cat "$hwmon/name" 2>/dev/null)
    case "$name" in
        coretemp|k10temp|zenpower)
            temp=$(cat "$hwmon/temp1_input" 2>/dev/null)
            if [ -n "$temp" ]; then
                echo "CPU ($name): $((temp/1000))°C"
            fi
            ;;
        amdgpu|nvidia)
            temp=$(cat "$hwmon/temp1_input" 2>/dev/null)
            if [ -n "$temp" ]; then
                echo "GPU ($name): $((temp/1000))°C"
            fi
            ;;
    esac
done
echo ""

# Fan detection
echo "Fan Sensors:"
echo "------------"
for hwmon in /sys/class/hwmon/hwmon*; do
    for fan in "$hwmon"/fan*_input; do
        if [ -f "$fan" ]; then
            name=$(cat "$hwmon/name" 2>/dev/null)
            rpm=$(cat "$fan" 2>/dev/null)
            fannum=$(basename "$fan" | sed 's/fan\([0-9]*\)_input/\1/')
            echo "Fan $fannum ($name): ${rpm} RPM"
        fi
    done
done
echo ""

# WMI devices
echo "WMI Devices:"
echo "------------"
if [ -d /sys/bus/wmi/devices ]; then
    for wmi in /sys/bus/wmi/devices/*; do
        guid=$(basename "$wmi")
        # Known Clevo/Tongfang WMI GUIDs
        case "$guid" in
            ABBC0F6F-8EA1-11D1-00A0-C90629100000)
                echo "✓ $guid - Clevo WMI"
                ;;
        esac
    done
else
    echo "No WMI devices found"
fi
echo ""

# Battery
echo "Battery:"
echo "--------"
for bat in /sys/class/power_supply/BAT*; do
    if [ -d "$bat" ]; then
        status=$(cat "$bat/status" 2>/dev/null)
        capacity=$(cat "$bat/capacity" 2>/dev/null)
        echo "$(basename $bat): $capacity% ($status)"
    fi
done
echo ""

# Summary
echo "=== Compatibility Summary ==="
echo ""

compatible=true

if [ ! -f /sys/kernel/debug/ec/ec0/io ]; then
    echo "⚠ EC access not available - fan/power control may not work"
    compatible=false
fi

# Check for known model patterns
product=$(cat /sys/class/dmi/id/product_name 2>/dev/null)
case "$product" in
    *PH4*|*PH6*|*Revolt*|*CLEVO*|*Tongfang*)
        echo "✓ Compatible hardware detected: $product"
        ;;
    *)
        echo "⚠ Unknown hardware model: $product"
        echo "  The software may still work if using Clevo/Tongfang EC"
        ;;
esac

echo ""
echo "Run 'sudo revolt-control status' to test functionality."
