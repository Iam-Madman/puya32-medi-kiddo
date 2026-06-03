# py32f0-template

Template project for the Puya PY32F0 MCU family, forked from [IOsetting/py32f0-template](https://github.com/IOsetting/py32f0-template).

- Supports GNU Arm Embedded Toolchain
- Supports J-Link, DAPLink/PyOCD, and ST-Link V2 (via custom OpenOCD) programmers
- Supports VSCode

---

# PY32F0 Family Overview

PY32F0 are cost-effective Arm Cortex-M0+ microcontrollers with a wide operating voltage range (1.7V–5.5V). Datasheets and reference manuals are on the [upstream wiki](https://github.com/IOsetting/py32f0-template/wiki).

| Series | Frequency | Flash | SRAM |
|--------|-----------|-------|------|
| PY32F002B | 24 MHz | 24 KB | 3 KB |
| PY32F002A | 48 MHz | 20 KB | 3 KB |
| PY32F003 | 48 MHz | 16–64 KB | 2–8 KB |
| PY32F030 | 48 MHz | 16–64 KB | 2–8 KB |
| PY32F040/071/072 | 72 MHz | 128 KB | 16 KB |

PY32F07x adds CAN and USB peripherals.

---

# File Structure

```
├── Build                       # Build results
├── Docs                        # Datasheets and User Manuals
├── Examples
│   ├── PY32F002B               # HAL and LL examples
│   ├── PY32F07x                # HAL examples
│   └── PY32F0xx                # FreeRTOS, HAL, LL examples
├── Libraries
│   ├── CMSIS
│   ├── EPaper                  # Waveshare e-paper library
│   ├── FreeRTOS
│   ├── LDScripts               # Linker scripts
│   ├── PY32F002B_HAL_BSP / _HAL_Driver / _LL_BSP / _LL_Driver
│   ├── PY32F07x_HAL_BSP  / _HAL_Driver
│   └── PY32F0xx_HAL_BSP  / _HAL_Driver / _LL_BSP / _LL_Driver
├── Makefile
├── Misc
│   ├── Flash
│   │   ├── JLinkDevices        # JLink flash loaders
│   │   └── Sources             # Flash algorithm source code
│   ├── Puya.PY32F0xx_DFP.x.pack
│   └── SVD
├── User                        # Your application code
├── flash.sh                    # ST-Link / OpenOCD flash helper
├── rules.mk
└── README.md
```

---

# Requirements

- PY32F0 board (EVB or custom)
- Programmer — one of:
  - **ST-Link V2** (via custom OpenOCD, see below)
  - **J-Link** (SEGGER software)
  - **DAPLink** (PyOCD)
- GNU Arm Embedded Toolchain

---

# Building

## 1. Install GNU Arm Embedded Toolchain

```bash
sudo mkdir -p /opt/gcc-arm/
sudo tar xvf arm-gnu-toolchain-12.2.rel1-x86_64-arm-none-eabi.tar.xz -C /opt/gcc-arm/
cd /opt/gcc-arm/
sudo chown -R root:root arm-gnu-toolchain-12.2.rel1-x86_64-arm-none-eabi/
```

## 2. Clone This Repository

```bash
git clone https://github.com/<your-username>/py32f0-template.git
```

## 3. Install a Programmer

### Option A: ST-Link V2 via Custom OpenOCD

The upstream OpenOCD does not support PY32F0. Build the Puya fork:

```bash
git clone --recursive https://github.com/l0ud/openocd-puya.git
cd openocd-puya
sudo apt install autoconf automake libtool pkg-config libusb-1.0-0-dev
./bootstrap && ./configure --enable-stlink && make -j$(nproc) && sudo make install
```

Install the target config:

```bash
sudo mkdir -p /usr/local/share/openocd/scripts/target
sudo cp py32f0x.cfg /usr/local/share/openocd/scripts/target/
```

**`py32f0x.cfg`** (save to your project or the path above):

```tcl
# Puya PY32F0 target config
# Works with l0ud/openocd-puya + ST-Link V2
# Device ID: 0x60001000, 20KiB flash @ 0x08000000

source [find target/swj-dp.tcl]

if { [info exists CPUTAPID] } {
    set _CPUTAPID $CPUTAPID
} else {
    set _CPUTAPID 0x0bc11477  ;# Cortex-M0+ DAP ID
}

swj_newdap py32 cpu -expected-id $_CPUTAPID
dap create py32.dap -chain-position py32.cpu
target create py32.cpu cortex_m -dap py32.dap

flash bank py32f0x puyaf0x 0x08000000 0x5000 0 0 py32.cpu

reset_config none
```

**Hardware wiring:**

```
ST-Link V2 3.3V  →  PY32F0 VDD  (add 100µF decoupling cap)
ST-Link GND      →  PY32F0 GND
ST-Link SWDIO    →  PA13 (SWDIO) + 10kΩ pullup
ST-Link SWCLK    →  PA14 (SWCLK) + 10kΩ pullup
```

**Flashing with `flash.sh`:**

```bash
chmod +x flash.sh
./flash.sh          # Terminal 1 — starts OpenOCD
# Terminal 2:
telnet localhost 4444
reset halt
flash write_image erase Build/app.elf
verify_image Build/app.elf
reset run
exit
```

Expected output:
```
erased 20480 bytes from flash bank 0 at 0x08000000
wrote XXXXX bytes from file Build/app.elf
```

**Troubleshooting:**

| Issue | Fix |
|-------|-----|
| `Cannot identify target` | Use the l0ud/openocd-puya fork + `py32f0x.cfg` |
| Erase fails | Add 100µF cap; use `adapter speed 100` |
| `program` command fails | Use `telnet → flash write_image erase` instead |
| Voltage reads ~3.19V | Normal on breadboard; add decoupling caps |

### Option B: SEGGER J-Link

```bash
sudo dpkg -i JLink_Linux_V784f_x86_64.deb
cp -r Misc/Flash/JLinkDevices/ ~/.config/SEGGER/
```

### Option C: PyOCD (DAPLink or J-Link)

```bash
pip install pyocd
pyocd pack install py32f030x8   # adjust for your variant
```

> Don't install PyOCD from apt — version 0.13.1 is too old.

## 4. Edit Makefile

Key settings to configure:

```makefile
MCU_TYPE          = PY32F072xB   # your MCU variant
USE_LL_LIB        ?= n           # y = use LL instead of HAL
ENABLE_PRINTF_FLOAT ?= n
USE_FREERTOS      ?= n
USE_DSP           ?= n
FLASH_PROGRM      ?= pyocd       # jlink or pyocd (ST-Link uses flash.sh)
ARM_TOOLCHAIN     ?= /usr/bin
JLINKEXE          ?= /opt/SEGGER/JLink/JLinkExe
PYOCD_EXE         ?= pyocd
```

## 5. Build and Flash

```bash
make clean
make
make flash          # uses FLASH_PROGRM; for ST-Link use flash.sh instead
```

---

# Debugging in VSCode

Install the **Cortex Debug** extension and add a config to `launch.json`:

```json
{
    "armToolchainPath": "/opt/gcc-arm/arm-gnu-toolchain-12.2.rel1-x86_64-arm-none-eabi/bin/",
    "toolchainPrefix": "arm-none-eabi",
    "name": "Cortex Debug",
    "cwd": "${workspaceFolder}",
    "executable": "${workspaceFolder}/Build/app.elf",
    "request": "launch",
    "type": "cortex-debug",
    "runToEntryPoint": "Reset_Handler",
    "servertype": "jlink",
    "device": "PY32F030X8",
    "interface": "swd",
    "svdFile": "${workspaceFolder}/Misc/SVD/py32f030xx.svd",
    "showDevDebugOutput": "vscode",
    "swoConfig": {
        "enabled": true,
        "cpuFrequency": 8000000,
        "swoFrequency": 4000000,
        "source": "probe",
        "decoders": [
            {
                "label": "ITM port 0 output",
                "type": "console",
                "port": 0,
                "showOnStartup": true,
                "encoding": "ascii"
            }
        ]
    }
}
```

If Cortex Debug can't find JLinkGDBServerCLExe, add to `settings.json`:
```json
"cortex-debug.JLinkGDBServerPath": "/opt/SEGGER/JLink/JLinkGDBServerCLExe"
```

---

# Examples

More examples are in the `Examples/` folder. Copy the contents into `User/` to try them.

---

# Links

- Upstream template: https://github.com/IOsetting/py32f0-template
- Puya product page (datasheets): https://www.puyasemi.com/mcu_weichuliqi.html
- OpenOCD Puya fork: https://github.com/l0ud/openocd-puya
- PyOCD: https://pyocd.io/
- Arm GNU Toolchain: https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads
- SEGGER J-Link: https://www.segger.com/downloads/jlink/
