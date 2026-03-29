# Quick Setup Guide - Peltier Controller v2.0

## What's in the ZIP

```
PeltierController/
├── platformio.ini          # PlatformIO configuration
├── README.md               # Full documentation
├── include/                # 8 header files
│   ├── config.h
│   ├── data_structures.h
│   ├── settings_manager.h
│   ├── hardware_manager.h
│   ├── display_manager.h
│   ├── button_manager.h
│   ├── menu_handler.h
│   └── control_manager.h
├── src/                    # 7 implementation files
│   ├── main.cpp
│   ├── settings_manager.cpp
│   ├── hardware_manager.cpp
│   ├── display_manager.cpp
│   ├── button_manager.cpp
│   ├── menu_handler.cpp
│   └── control_manager.cpp
└── data/                   # For SPIFFS files (optional)
```

## Installation Steps

### 1. Extract the ZIP
Extract `PeltierController_v2.0.zip` to your projects folder.

### 2. Open in PlatformIO
- Open VSCode with PlatformIO extension
- File → Open Folder → Select `PeltierController` folder
- PlatformIO will automatically detect the project

### 3. Install Dependencies
PlatformIO will automatically install these libraries:
- Adafruit GFX Library
- Adafruit ST7735 and ST7789 Library
- Adafruit MAX31865 Library
- Adafruit BusIO
- ArduinoJson v7

Or manually:
```bash
cd PeltierController
pio lib install
```

### 4. Build the Project
```bash
pio run
```

### 5. Upload to ESP32
```bash
pio run --target upload
```

### 6. Monitor Serial Output
```bash
pio device monitor
```

## Hardware Checklist

Before powering on:

- [ ] ESP32 DevKit V1 connected
- [ ] ST7789 1.9" display wired (GPIO 15,2,4,32,18,23)
- [ ] 5 buttons connected with pullups (GPIO 27,34,35,36,39)
- [ ] I2C pullups installed (4.7kΩ on GPIO 21,22)
- [ ] ATtiny boards powered and addressed (0x20-0x23)
- [ ] MAX31865 modules connected via SPI
- [ ] PT100 sensors wired to MAX31865 modules

## First Boot

1. **Display shows**: "Peltier Control - Initializing..."
2. **System detects** boards and sensors
3. **Main menu** appears
4. **Serial output** shows detection results

## Default Settings

The system starts with these defaults:
- **High Temp Limit**: 80°C
- **Low Temp Limit**: -10°C
- **Delta Limit**: 30°C
- **PID Kp**: 2.0
- **PID Ki**: 0.0
- **PID Kd**: 0.0

These are stored in `/default_settings.json` on SPIFFS.

## Customizing Defaults (Optional)

To set your own default settings:

1. Create `data/default_settings.json`:
```json
{
  "num_boards": 4,
  "boards": [
    {
      "address": 32,
      "temp_high_limit": 60.0,
      "temp_low_limit": 0.0,
      "delta_limit": 20.0,
      "pid_kp": 1.5,
      "pid_ki": 0.0,
      "pid_kd": 0.0
    }
  ]
}
```

2. Upload to SPIFFS:
```bash
pio run --target uploadfs
```

## Testing the System

### 1. Check Status Screen
- Navigate: Main → Status
- Verify all temperature readings
- Check PWM and relay status

### 2. Test Safety Limits
- Navigate: Main → Settings → Temp Limits
- Set conservative limits
- Test by heating/cooling beyond limits
- Verify automatic shutdown

### 3. Run Simple Test
- Navigate: Main → Run
- Enable one board
- Set target: 25°C
- Choose sensor: LOW
- Set mode: HEAT
- Press START
- Watch temperature approach target
- PWM should adjust automatically

### 4. Emergency Stop
- During a run, press ENTER
- All boards should stop immediately
- PWM goes to 0%

## Control Modes

### Heating Mode
- Relay: NORMAL position
- If temp < target → Increase PWM
- If temp > target → Decrease PWM to 0%
- **No polarity switching**

### Cooling Mode
- Relay: REVERSED position  
- If temp > target → Increase PWM
- If temp < target → Decrease PWM to 0%
- **No polarity switching**

## Troubleshooting

### "No boards detected"
→ Check I2C connections and pullups

### "SPIFFS init failed"
→ Run: `pio run --target erase` then re-upload

### Display blank
→ Check backlight (GPIO 32) and SPI connections

### Buttons not responding
→ Add 10kΩ pullups to GPIOs 34,35,36,39

### Settings not saving
→ Check SPIFFS is enabled in platformio.ini
→ Verify flash has space (needs ~4KB)

## Advanced Configuration

### Changing I2C Addresses
Settings → Board Addresses → Select board → UP/DOWN to change

### Tuning PID
Settings → PID Settings → Select board → Adjust Kp/Ki/Kd

**Start with**: Kp=2.0, Ki=0.0, Kd=0.0 (proportional only)

### Adjusting Safety Limits
Settings → Temp Limits → Select board → Adjust High/Low/Delta

## Serial Commands

The system outputs detailed logs at 115200 baud:

**System startup**:
```
=================================
ESP32 Peltier Controller v2.0
Modular with JSON Settings
=================================

Initializing display...
Initializing hardware...
Detected 2 boards
```

**During run**:
```
PID B0: Tgt=30.0 Cur=25.3 Err=4.70 PWM=47% Mode=HEAT
```

**Safety violation**:
```
!!! SAFETY VIOLATION - Board 0: MAX31865 sensor 0 over limit: 85.2°C
```

## File Structure Explained

**Header files** (`.h` in `include/`):
- Define interfaces and data structures
- No implementation code

**Implementation files** (`.cpp` in `src/`):
- Actual functionality
- Implements headers

**Main file** (`main.cpp`):
- Program entry point
- Initialization
- Main loop

## Next Steps

1. ✅ Upload and test basic functionality
2. ✅ Calibrate temperature sensors
3. ✅ Set appropriate safety limits
4. ✅ Tune PID parameters for your system
5. ✅ Create custom default settings if needed
6. ✅ Run actual temperature control experiments

## Support

For issues, check:
- Serial output at 115200 baud
- README.md for full documentation
- Code comments in header files

## Important Notes

⚠️ **Fixed Polarity**: Mode is set once per run and never changes
⚠️ **Safety First**: System only shuts down (PWM=0), never reverses polarity
⚠️ **JSON Settings**: All settings auto-save when edited in menus
⚠️ **External Pullups**: Required for GPIOs 34,35,36,39

---

Happy temperature controlling! 🌡️
