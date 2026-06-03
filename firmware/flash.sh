#!/bin/bash
# flash.sh - PY32F0 reliable manual flasher

echo "=== Starting OpenOCD server ==="
echo "Open Terminal 2 and run: telnet localhost 4444"
echo ""
echo "Then type these commands ONE BY ONE (Enter after each):"
echo "1. reset halt"
echo "2. flash write_image erase Build/app.elf" 
echo "3. verify_image Build/app.elf"
echo "4. reset run"
echo "5. exit"
echo ""
echo "Press Enter to continue..."
read

# Kill existing and start OpenOCD
pkill -f openocd || true
openocd -s /usr/local/share/openocd/scripts \
  -f interface/stlink.cfg \
  -c "adapter speed 100" \
  -f target/py32f0x.cfg
