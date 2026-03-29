# ATtiny85 Firmware - Safety Enhanced Version

## Overview

This firmware runs on the ATtiny85 microcontrollers that control each Peltier module. It provides:
- PWM control for buck converter
- Relay control for polarity switching
- 3× DS18B20 temperature monitoring (MOSFET, Inductor 1, Inductor 2)
- **NEW: Autonomous safety shutdown** (even if ESP32 fails)
- I2C slave interface for ESP32 communication

## Key Safety Features

### 1. Independent Safety Monitoring
The ATtiny continuously monitors temperature sensors in the main loop and will autonomously shut down if critical temperatures are reached, **even if the ESP32 crashes or loses communication**.

### 2. Safety Thresholds
```cpp
TEMP_CRITICAL  = 100°C   // Immediate autonomous shutdown
TEMP_WARNING   = 80°C    // Warning flag set, ESP32 notified
TEMP_RECOVERY  = 70°C    // Allow recovery and restart
```

### 3. Safety Behavior

**Critical Overheat (>100°C)**:
1. PWM immediately set to 0
2. Safety shutdown flag set
3. ESP32 cannot override (PWM locked at 0)
4. Status register bit 1 set (0x02)

**Warning Level (>80°C)**:
1. Status register bit 1 set
2. PWM still controllable by ESP32
3. ESP32 emergency fan activates

**Recovery (<70°C)**:
1. Safety shutdown clears
2. PWM control restored
3. Status register bit 1 cleared

## Changes from Original

### Added:
- `safety_shutdown` flag - prevents PWM control during emergency
- `safety_check_quick()` - non-blocking temperature check in main loop
- Continuous monitoring every ~16ms
- PWM lockout during safety shutdown
- Recovery mechanism when temps normalize

### Modified:
- `ow_read_temp_blocking()` - now calls `safety_check_quick()` after reading
- `i2c_receive()` - PWM writes ignored if `safety_shutdown` active
- Main loop - continuous safety checks without blocking I2C

### Unchanged:
- I2C communication protocol
- Temperature reading on-demand
- ROM ID storage and access
- PWM and relay control (when not in shutdown)

## Register Map

| Address | Register | Access | Description |
|---------|----------|--------|-------------|
| 0x00 | PWM_DUTY | R/W | PWM duty cycle (locked if safety_shutdown) |
| 0x01 | RELAY_STATE | R/W | Relay control |
| 0x02 | STATUS | R | Bit 0: Sensor fault, Bit 1: Overheat, Bit 2: Relay state |
| 0x03 | SENSOR_COUNT | R | Number of DS18B20 detected |
| 0x10-0x11 | TEMP_MOSFET | R | MOSFET temperature (signed 16-bit) |
| 0x12-0x13 | TEMP_INDUCTOR1 | R | Inductor 1 temperature |
| 0x14-0x15 | TEMP_INDUCTOR2 | R | Inductor 2 temperature |
| 0xFF | CMD_READ_TEMP | W | Trigger temperature conversion |

## Building and Uploading

### Quick Upload for Each Board

Your platformio.ini is configured for easy multi-board programming:

```bash
# Board 1 (I2C address 0x20)
pio run -e board1 -t upload

# Board 2 (I2C address 0x21)
pio run -e board2 -t upload

# Board 3 (I2C address 0x22)
pio run -e board3 -t upload

# Board 4 (I2C address 0x23)
pio run -e board4 -t upload
```

**Note**: Connect USBasp to the board you're programming before each upload.

### Alternative Programmers

Your config supports multiple programmer types:

**Using Arduino as ISP**:
```bash
pio run -e board1_arduino_isp -t upload
```

**Using USBasp** (default):
```bash
pio run -e board1_usbasp -t upload
```

**Using Atmel AVR ISP mkII**:
```bash
pio run -e board1_avrisp2 -t upload
```

### Configuration Details

From your platformio.ini:
- **Platform**: atmelavr with ATTinyCore
- **Board**: ATtiny45 (also works with ATtiny85)
- **Clock**: 4MHz (8MHz internal / 2)
- **Upload**: USBasp on COM5 @ 19200 baud
- **Fuses**: 
  - lfuse: 0xE2 (8MHz internal)
  - hfuse: 0xDF
  - efuse: 0xFF

### No Manual Editing Required!

The I2C address is set automatically via build flags:
- `board1` → 0x20
- `board2` → 0x21
- `board3` → 0x22
- `board4` → 0x23

**You don't need to edit main.cpp** - just select the correct environment!

### Adjust Safety Thresholds

Edit lines 20-22:
```cpp
#define TEMP_CRITICAL  (100 * 16)  // 100°C
#define TEMP_WARNING   (80 * 16)   // 80°C
#define TEMP_RECOVERY  (70 * 16)   // 70°C
```

Temperature is in units of 1/16°C (DS18B20 format).

## Testing

### Test Safety Shutdown

1. Upload firmware to ATtiny
2. Connect temperature sensor
3. Heat sensor above 100°C (carefully!)
4. Verify PWM goes to 0 immediately
5. Cool below 70°C
6. Verify PWM control restores

### Test I2C Communication

```cpp
// On ESP32:
Wire.write(0x00);        // Select PWM register
Wire.write(128);         // Set 50% duty
// Should work if temp OK, ignored if in shutdown

Wire.write(0x02);        // Select STATUS register
uint8_t status = Wire.read();
// Bit 1 = overheat flag
```

## Pin Connections

| ATtiny Pin | Function | Connected To |
|------------|----------|--------------|
| 1 (PB5/RESET) | Reset/ISP | 10kΩ to VCC, ISP header |
| 2 (PB3) | Relay Control | MOSFET gates (K1/K2) |
| 3 (PB4) | OneWire | DS18B20 sensors (3×) |
| 4 (GND) | Ground | GND |
| 5 (PB0/SDA) | I2C Data | ESP32 via level shifter |
| 6 (PB1/PWM) | PWM Output | Optocoupler (6N137) |
| 7 (PB2/SCL) | I2C Clock | ESP32 via level shifter |
| 8 (VCC) | Power | +5V |

## Troubleshooting

### PWM Not Working
- Check if safety shutdown active (read STATUS register bit 1)
- Verify temperature sensors working
- Check if temps below TEMP_CRITICAL

### I2C Communication Fails
- Verify address matches ESP32 configuration
- Check pullup resistors (4.7kΩ on both SDA/SCL)
- Verify level shifter working (5V ↔ 3.3V)

### Temperature Always 0
- Check OneWire pullup (4.7kΩ on PB4)
- Verify DS18B20 sensors connected properly
- Check ROM IDs detected (register 0x03 should show count)

### Safety Shutdown Won't Clear
- Verify all temperatures below TEMP_RECOVERY (70°C)
- Check for sensor faults
- Power cycle the ATtiny

## Safety Redundancy

With this firmware, you now have **3 layers of safety**:

1. **ATtiny Local (This Firmware)**: Autonomous shutdown >100°C
2. **ESP32 Emergency Fan**: Activates >80°C, runs fan at 100%
3. **ESP32 Limit Checks**: User-configurable limits on MAX31865

Even if the ESP32 completely fails, the ATtiny will protect the hardware!

## License

Same as main project - provided as-is for educational purposes.
