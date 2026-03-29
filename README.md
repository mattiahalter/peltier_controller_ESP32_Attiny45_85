# ESP32 Peltier Controller v2.0

Modular temperature control system for up to 4 Peltier modules with TFT display, JSON settings, and fixed-polarity PID control.

## Key Features

### Architecture
- **Modular Design**: Separated into multiple C++ modules for maintainability
- **JSON Settings**: User settings and defaults stored in SPIFFS as JSON
- **Fixed Polarity Control**: During each run, polarity is set once and never switches
- **Safety First**: Emergency shutdown sets PWM to 0 (no polarity reversal)

### Hardware Support
- ESP32 DevKit V1 with 16MB flash
- ST7789 1.9" TFT Display (170x320 pixels)
- Up to 4 ATtiny85 slave boards (I2C)
- 8 MAX31865 PT100 temperature sensors (SPI)
- 5-button navigation (UP, DOWN, LEFT, RIGHT, ENTER)

### Control Features
✅ Auto-detection of boards and sensors  
✅ PID temperature control (fixed mode per run)  
✅ Real-time monitoring of 11 sensors per board  
✅ JSON-based settings storage  
✅ Safety monitoring with automatic shutdown  
✅ Intuitive graphical menu system  

## Project Structure

```
PeltierController/
├── platformio.ini          # Build configuration
├── README.md               # This file
├── include/                # Header files
│   ├── config.h            # Pin definitions and constants
│   ├── data_structures.h   # Data types and enums
│   ├── settings_manager.h  # JSON settings handler
│   ├── hardware_manager.h  # I2C/SPI communications
│   ├── display_manager.h   # TFT display and menus
│   ├── button_manager.h    # Button input handler
│   ├── menu_handler.h      # Menu navigation logic
│   └── control_manager.h   # PID and safety control
├── src/                    # Implementation files
│   ├── main.cpp            # Main program
│   ├── settings_manager.cpp
│   ├── hardware_manager.cpp
│   ├── display_manager.cpp
│   ├── button_manager.cpp
│   ├── menu_handler.cpp
│   └── control_manager.cpp
└── data/                   # SPIFFS data (optional)
    └── default_settings.json
```

## Important Design Changes

### Fixed Polarity Control

**Unlike the previous version**, this implementation uses **fixed polarity** during each run:

1. **At Run Start**: User selects HEATING or COOLING mode
2. **During Run**: Relay polarity is SET ONCE and never changes
3. **PID Control**: Only adjusts PWM duty cycle (0-100%)
4. **Overshoot Handling**: If temperature overshoots, PWM goes to 0% (system coasts)

**Safety Shutdown**: Simply sets PWM to 0%, does NOT reverse polarity.

### JSON Settings

Settings are stored in SPIFFS as JSON files:

- `/default_settings.json` - Factory defaults
- `/settings.json` - User-modified settings

**Example settings.json:**
```json
{
  "num_boards": 2,
  "saved_at": 123456,
  "boards": [
    {
      "address": 32,
      "temp_high_limit": 80.0,
      "temp_low_limit": -10.0,
      "delta_limit": 30.0,
      "pid_kp": 2.0,
      "pid_ki": 0.0,
      "pid_kd": 0.0
    },
    {
      "address": 33,
      "temp_high_limit": 80.0,
      "temp_low_limit": -10.0,
      "delta_limit": 30.0,
      "pid_kp": 2.0,
      "pid_ki": 0.0,
      "pid_kd": 0.0
    }
  ]
}
```

## Building and Uploading

### Using PlatformIO (Recommended)

```bash
# Install dependencies
pio lib install

# Build
pio run

# Upload
pio run --target upload

# Upload filesystem (SPIFFS)
pio run --target uploadfs

# Monitor serial output
pio device monitor
```

### First-Time SPIFFS Setup

The first time you run the code, it will automatically create `default_settings.json` if it doesn't exist. You can also manually upload settings files:

1. Create `data/default_settings.json` with your preferred defaults
2. Run `pio run --target uploadfs`

## Pin Connections

### Critical Connections
```
ESP32 → MAX31865 Sensors (SPI)
  GPIO 18 → SCLK (all sensors)
  GPIO 19 → MISO (all sensors)
  GPIO 23 → MOSI (all sensors)
  GPIO 5,12,13,14,16,17,25,26 → Individual CS pins

ESP32 → ATtiny Boards (I2C)
  GPIO 21 → SDA (4.7kΩ pullup to 3.3V)
  GPIO 22 → SCL (4.7kΩ pullup to 3.3V)

ESP32 → ST7789 Display
  GPIO 15 → CS
  GPIO 2  → DC
  GPIO 4  → RST
  GPIO 23 → MOSI (shared with MAX31865)
  GPIO 18 → SCLK (shared with MAX31865)
  GPIO 32 → Backlight

Buttons (Active HIGH, all need pulldown to 0V)
  GPIO 27 → LEFT   (internal pullup OK)
  GPIO 34 → RIGHT  (external 10kΩ required)
  GPIO 35 → UP     (external 10kΩ required)
  GPIO 36 → DOWN   (external 10kΩ required)
  GPIO 39 → ENTER  (external 10kΩ required)

Fan Control (4-wire PWM fan)
  GPIO 12 → Fan PWM (blue wire)
  GND → Fan GND (black wire)
  12V → Fan 12V (yellow wire)
  (green wire = tachometer, optional, not connected)
```

## Menu Navigation

```
MAIN MENU
  Settings ────────┐
    Board Addresses│  Controls:
    Temp Limits    │  - UP/DOWN: Navigate items
    PID Settings   │  - ENTER: Select/Edit
    Back          ─┘  - LEFT: Back/Cancel
                      - RIGHT: Fast adjust (in edit mode)
  
  Status ──────────┐
    [Live data]    │  View all sensors
                   │  PWM and relay status
  
  Run ─────────────┐
    Config         │  Enable boards
      Target temp  │  Set mode (HEAT/COOL)
      Sensor       │  Choose control sensor
      Mode         │  START run
    START          │
    [ACTIVE] ──────┘  ENTER to emergency stop
```

## Control Behavior

### Normal Operation

1. User configures run (target temp, mode)
2. Press START
3. Relay set to HEATING or COOLING mode (fixed)
4. PID calculates error and adjusts PWM
5. If temp < target in HEAT mode → increase PWM
6. If temp > target in HEAT mode → decrease PWM to 0%
7. No polarity switching during run

### Safety Shutdown

If any sensor exceeds limits:
1. PWM set to 0% immediately
2. Board marked as stopped
3. If all boards stop → run ends
4. User must manually restart

**Safety does NOT reverse polarity** - it only stops power.

## PID Tuning

Default (Proportional-only):
```
Kp = 2.0
Ki = 0.0
Kd = 0.0
```

- Increase Kp for faster response (may overshoot)
- Decrease Kp for slower, stable response
- Add Ki (0.1-0.5) only if steady-state error exists
- Add Kd (0.5-1.0) only if excessive overshoot

## Library Dependencies

- Adafruit GFX Library (^1.11.9)
- Adafruit ST7735 and ST7789 Library (^1.10.3)
- Adafruit MAX31865 Library (^1.6.1)
- Adafruit BusIO (^1.15.0)
- ArduinoJson (^7.2.1)

## Troubleshooting

### Settings Not Saving
- Check SPIFFS is properly initialized
- Verify enough flash space (needs ~4KB)
- Check serial output for JSON errors
- Try: `pio run --target erase` then re-upload

### No Boards Detected
- Check I2C pullups (4.7kΩ to 3.3V)
- Verify ATtiny addresses (default 0x20-0x23)
- Check power to ATtiny boards

### Display Issues
- Verify ST7789 compatibility
- Check SPI shared pins (18, 23)
- Ensure backlight (GPIO 32) is HIGH

### Buttons Not Working
- Add external pullups to GPIOs 34,35,36,39
- GPIO 27 has internal pullup
- Test with multimeter (3.3V unpressed, 0V pressed)

## Serial Debug Output

Connect at 115200 baud for detailed logging:
- System initialization
- Board/sensor detection
- Settings load/save
- PID calculations
- Safety violations

## License

This project is provided as-is for educational and research purposes.

## Version History

- **v2.0**: Modular architecture, JSON settings, fixed polarity control
- **v1.0**: Original monolithic version with polarity switching

---

**Key Improvement**: Fixed polarity prevents thermal shock and simplifies control logic!

## Fan Control

The system includes automatic fan control on GPIO 12:

### Hardware Connection

**4-Wire PC Fan Pinout**:
- Pin 1 (Black) → GND
- Pin 2 (Yellow) → 12V supply
- Pin 3 (Green) → Tachometer (optional, not connected)
- Pin 4 (Blue) → ESP32 GPIO 12 (PWM signal)

**Note**: Most 4-wire fans accept 3.3V PWM directly. If your fan requires 5V PWM, use a simple level shifter on the blue wire.

### Fan Speed Control

The fan speed is automatically controlled based on system load:
- **Minimum**: 30% (prevents fan stall)
- **Maximum**: 100%
- **PWM Frequency**: 25kHz (standard for PC fans)

You can manually control fan speed through the hardware manager:
```cpp
hardware_mgr.setFanSpeed(50);  // Set to 50%
uint8_t speed = hardware_mgr.getFanSpeed();  // Read current speed
```

### Adding Fan Control to Menu (Future Enhancement)

The fan control can be extended to include:
- Manual speed control in settings
- Automatic speed based on max temperature
- Fan curve configuration
- RPM monitoring (if tachometer connected)

