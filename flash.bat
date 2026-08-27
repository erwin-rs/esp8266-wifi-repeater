@echo off
setlocal
set PORT=%1
if "%PORT%"=="" set PORT=COM3

echo ==================================================
echo   Flashing ESP8266 Turbo Wi-Fi Repeater Firmware
echo ==================================================
echo Target port: %PORT% (Usage: flash.bat COMx)

python -m esptool --port %PORT% --baud 460800 write_flash --flash_size 4MB --flash_freq 80m --flash_mode dio 0x00000 firmware\esp8266_turbo_repeater.bin

if %ERRORLEVEL% EQU 0 (
    echo ==================================================
    echo [+] Flashing completed successfully!
    echo [+] Connect to Wi-Fi SSID 'ESP8266-Repeater-Setup' and open http://192.168.4.1
    echo ==================================================
) else (
    echo [!] Flashing failed. Please check COM port and cable connection.
)
pause
