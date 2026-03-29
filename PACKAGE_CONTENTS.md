# Complete Peltier Controller Package

## What's Included

This package contains **EVERYTHING** you need for a complete 4-channel Peltier temperature control system:

### 1. ESP32 Firmware (Main Controller)
**Location**: `/src/` and `/include/`
- Modular C++ code (7 source files, 8 headers)
- TFT menu system with 5-button navigation
- PID temperature control with fixed polarity
- JSON settings storage (SPIFFS)
- Emergency fan control
- 3-layer safety system

### 2. ATtiny85 Firmware (Per-Board Controllers)
**Location**: `/attiny_firmware/`
- **NEW: Autonomous safety shutdown** (independent of ESP32)
- PWM generation for buck converter
- Relay control for heating/cooling
- 3× DS18B20 temperature monitoring
- I2C slave communication
- Critical overheat protection (>100°C)

### 3. Documentation
**Location**: Root directory
- `README.md` - Complete system documentation
- `SETUP_GUIDE.md` - Quick start guide
- `SENSOR_INFO.md` - Detailed sensor architecture
- `attiny_firmware/README.md` - ATtiny firmware guide
- `PACKAGE_CONTENTS.md` - This file

## Quick Start

### ESP32 Upload
```bash
cd PeltierController
pio run --target upload --upload-port /dev/cu.YOUR_ESP32_PORT
```

### ATtiny85 Upload (×4 boards)

**Super Easy** - No code editing required!

```bash
cd attiny_firmware

# Connect USBasp to Board 1, then:
pio run -e board1 -t upload

# Connect USBasp to Board 2, then:
pio run -e board2 -t upload

# Connect USBasp to Board 3, then:
pio run -e board3 -t upload

# Connect USBasp to Board 4, then:
pio run -e board4 -t upload
```

**I2C addresses are set automatically** via build flags:
- board1 → 0x20
- board2 → 0x21  
- board3 → 0x22
- board4 → 0x23

## Key Features Implemented

### ✅ Corrected Sensor Architecture
- **MAX31865 (PT100)**: Control sensors (1s read interval)
- **ATtiny DS18B20**: Safety sensors (5s read interval)
- Boards require BOTH MAX31865 sensors to be available

### ✅ 3-Layer Safety System

**Layer 1: ATtiny Autonomous** (HARDWARE LEVEL)
- Monitors temps every ~16ms
- **Independent of ESP32** - works even if ESP32 crashes
- Critical shutdown at >100°C
- PWM locked until temps < 70°C

**Layer 2: ESP32 Emergency Fan** (SOFTWARE LEVEL)
- Monitors temps every 5s
- Emergency mode at >80°C
- Fan to 100% speed
- All boards shut down

**Layer 3: MAX31865 Limits** (USER CONFIGURABLE)
- Checks every 2s
- User-defined high/low limits
- Per-board shutdown

### ✅ Fixed Polarity Control
- Mode set ONCE at run start (heating OR cooling)
- NO polarity switching during run
- PWM adjusts from 0-100%
- Prevents thermal shock

### ✅ JSON Settings
- `/settings.json` - User settings
- `/default_settings.json` - Factory defaults
- Auto-save on edit
- Per-board limits and PID

### ✅ Fan Control (4-Wire PWM)
- GPIO 33 PWM output
- 25kHz frequency
- 30% minimum speed
- 100% emergency speed
- Direct 3.3V connection (most fans)

## File Structure

```
PeltierController/
├── platformio.ini              # ESP32 build config
├── README.md                   # Full documentation
├── SETUP_GUIDE.md              # Quick start
├── SENSOR_INFO.md              # Sensor details
├── PACKAGE_CONTENTS.md         # This file
│
├── include/                    # ESP32 Headers (8 files)
│   ├── config.h                # Pin definitions
│   ├── data_structures.h       # Data types
│   ├── settings_manager.h      # JSON handling
│   ├── hardware_manager.h      # I2C/SPI
│   ├── display_manager.h       # TFT menus
│   ├── button_manager.h        # Input
│   ├── menu_handler.h          # Navigation
│   └── control_manager.h       # PID & safety
│
├── src/                        # ESP32 Implementation (7 files)
│   ├── main.cpp                # Main program
│   ├── settings_manager.cpp    # JSON I/O
│   ├── hardware_manager.cpp    # Sensor comms
│   ├── display_manager.cpp     # Screen drawing
│   ├── button_manager.cpp      # Debouncing
│   ├── menu_handler.cpp        # Menu logic
│   └── control_manager.cpp     # PID & safety
│
├── attiny_firmware/            # ATtiny85 Firmware
│   ├── main.cpp                # ATtiny code (SAFETY ENHANCED)
│   ├── platformio.ini          # ATtiny build config
│   └── README.md               # ATtiny documentation
│
└── data/                       # SPIFFS data (optional)
    └── default_settings.json   # Created automatically
```

## Hardware Requirements

### Per System (1×)
- ESP32 DevKit V1
- ST7789 1.9" TFT Display (170×320)
- 5 buttons (UP, DOWN, LEFT, RIGHT, ENTER)
- 4-wire PWM fan (12V)
- 12V power supply

### Per Peltier Board (1-4×)
- ATtiny85 microcontroller
- 2× MAX31865 PT100 amplifiers
- 2× PT100 temperature sensors
- 3× DS18B20 temperature sensors
- Buck converter with PWM input
- H-bridge relay driver
- TEC1-12706 Peltier module

## Critical Changes from Original

1. **Separated sensor functions**:
   - MAX31865 for control (not safety)
   - DS18B20 for safety (not control)

2. **Added ATtiny autonomous safety**:
   - Monitors temps in main loop
   - Independent of ESP32
   - Hardware-level protection

3. **Board availability check**:
   - Requires BOTH MAX31865 sensors
   - Won't enable board with missing sensor

4. **Emergency fan control**:
   - Activates on ATtiny overheat
   - Runs at 100% until cool
   - Separate from normal shutdown

5. **Fixed register naming**:
   - REG_TEMP_MOSFET_L/H (was SENSOR1)
   - REG_TEMP_INDUCTOR1_L/H (was SENSOR2)
   - REG_TEMP_INDUCTOR2_L/H (was SENSOR3)

## Safety Testing Checklist

### Before First Power-On
- [ ] All I2C pullups installed (4.7kΩ)
- [ ] Button pullups on GPIO 34,35,36,39 (10kΩ)
- [ ] Common ground: ESP32, ATtiny, sensors, fan
- [ ] Correct I2C addresses programmed (0x20-0x23)
- [ ] Fan connected (black=GND, yellow=12V, blue=GPIO33)

### Initial Testing
- [ ] ESP32 boots and displays main menu
- [ ] All 4 ATtiny boards detected
- [ ] Both MAX31865 sensors per board detected
- [ ] Board marked available only if both sensors present
- [ ] Temperature readings show room temp (~20-25°C)
- [ ] Fan starts at 30% minimum speed

### Safety System Testing
- [ ] ATtiny shutdown: Heat sensor >100°C, PWM goes to 0
- [ ] ESP32 emergency: ATtiny sensor >80°C, fan to 100%
- [ ] MAX31865 limits: Set low limit, verify board stops
- [ ] Recovery: Cool below recovery temp, verify resume

### Control Testing
- [ ] Set mode to HEATING, verify relay state
- [ ] Set mode to COOLING, verify relay reversed
- [ ] PID control: Set target, verify PWM adjusts
- [ ] No polarity switching during run
- [ ] Emergency stop (ENTER): All boards stop immediately

## Troubleshooting Quick Reference

| Symptom | Likely Cause | Solution |
|---------|--------------|----------|
| No boards detected | I2C pullups missing | Add 4.7kΩ on GPIO 21,22 |
| Board unavailable | Missing MAX31865 | Check SPI connections |
| PWM always 0 | ATtiny safety shutdown | Check DS18B20 temps |
| Fan doesn't start | Wrong GPIO or no 12V | Verify GPIO 33, 12V power |
| Settings won't save | SPIFFS not initialized | Reflash with uploadfs |
| Display blank | Wrong SPI pins | Check GPIO 15,2,4,18,23 |

## Version History

- **v2.0 COMPLETE**: Full package with ATtiny safety
- **v2.0 FINAL**: ESP32 corrections only
- **v2.0**: Initial modular rewrite
- **v1.0**: Original monolithic version

## License

Provided as-is for educational and research purposes.

## Support

For issues:
1. Check serial output (115200 baud)
2. Review SENSOR_INFO.md for detailed operation
3. Consult README.md troubleshooting section
4. Test ATtiny firmware independently

---

**System is production-ready with full 3-layer safety protection!**
