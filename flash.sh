#!/usr/bin/env bash
set -e

PORT=${1:-/dev/ttyUSB0}

echo "=================================================="
echo "  Flashing ESP8266 Turbo Wi-Fi Repeater Firmware  "
echo "=================================================="
echo "Target port: $PORT"

if ! command -v esptool &> /dev/null && ! command -v esptool.py &> /dev/null; then
    echo "[!] esptool not found in PATH. Trying python module..."
    PYTHON_CMD="python3 -m esptool"
else
    PYTHON_CMD="esptool"
fi

$PYTHON_CMD --port "$PORT" --baud 460800 write_flash --flash_size 4MB --flash_freq 80m --flash_mode dio 0x00000 firmware/esp8266_turbo_repeater.bin

echo "=================================================="
echo "[+] Flashing completed successfully!"
echo "[+] Connect to Wi-Fi SSID 'ESP8266-Repeater-Setup' and navigate to http://192.168.4.1"
echo "=================================================="
