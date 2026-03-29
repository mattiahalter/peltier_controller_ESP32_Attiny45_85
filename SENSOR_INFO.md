# Temperature Sensor Configuration

## Sensor Types and Purposes

### MAX31865 PT100 Sensors (SPI) - **CONTROL**
- **Purpose**: Temperature control via PID
- **Location**: Hot and cold sides of each Peltier
- **Read Interval**: 1 second
- **Count**: 2 per board (8 total maximum)
- **Requirement**: **BOTH sensors must be present** for board to be enabled

| Board | Low Side (CS) | High Side (CS) | Purpose |
|-------|---------------|----------------|---------|
| 0 | GPIO 5 | GPIO 12 | Peltier 1 control |
| 1 | GPIO 13 | GPIO 14 | Peltier 2 control |
| 2 | GPIO 16 | GPIO 17 | Peltier 3 control |
| 3 | GPIO 25 | GPIO 26 | Peltier 4 control |

### ATtiny85 DS18B20 Sensors (OneWire) - **SAFETY**
- **Purpose**: Safety monitoring with autonomous emergency shutdown
- **Location**: Power components on each board
- **Read Interval**: Checked every ~16ms in ATtiny main loop
- **ESP32 Request**: Every 5 seconds for monitoring
- **Count**: 3 per board (12 total maximum)
- **CRITICAL**: ATtiny has independent safety shutdown (does not rely on ESP32)

| Sensor | ATtiny Register | Monitors | Emergency Action |
|--------|-----------------|----------|------------------|
| 0 | 0x10-0x11 | Power MOSFET | ATtiny auto-shutdown (>100°C) |
| 1 | 0x12-0x13 | Inductor 1 (L1) | ATtiny auto-shutdown (>100°C) |
| 2 | 0x14-0x15 | Inductor 2 (L2) | ATtiny auto-shutdown (>100°C) |

## Safety System Operation

### Level 1: ATtiny Local Safety (AUTONOMOUS - INDEPENDENT)
The ATtiny continuously monitors all 3 temperature sensors every ~16ms in the main loop.

**Critical Overheat (>100°C)**:
1. ATtiny immediately sets PWM to 0%
2. PWM control **locked** - ESP32 cannot override
3. Status register bit 1 set (0x02)
4. Waits for all temps < 70°C before allowing recovery

**This happens even if**:
- ESP32 crashes
- ESP32 loses power
- I2C communication fails
- ESP32 software has bugs

### Level 2: ESP32 Emergency Fan Control
The ESP32 monitors ATtiny sensors for early warning.

**Trigger**: Any ATtiny sensor > 80°C (configurable: `FAN_EMERGENCY_TEMP`)

**Actions**:
1. Emergency stop all boards (PWM to 0%)
2. Fan speed set to 100%
3. System remains in emergency mode
4. Fan continues at full speed until all temps < 60°C (`FAN_EMERGENCY_RESET`)

**Recovery**:
- Once all sensors below 60°C, emergency mode deactivates
- Fan returns to minimum speed (30%)
- User must manually restart run

### Level 3: MAX31865 Limit Safety
ESP32 checks MAX31865 sensors against configured limits.

**Trigger**: Sensor exceeds `temp_high_limit` or below `temp_low_limit`

**Actions**:
1. Stop affected board (PWM to 0%)
2. Mark board as stopped
3. If all boards stopped, end run
4. Return to main menu

## Timing Summary

| Check | Interval | Purpose |
|-------|----------|---------|
| MAX31865 read | 1 second | Temperature control data |
| ATtiny read | 5 seconds | Safety monitoring |
| PID update | 500ms | Control loop (when running) |
| Safety check | 2 seconds | Limit enforcement |
| Display update | 200ms | UI refresh |

## Board Availability

A board is **ONLY available** if:
1. ✅ ATtiny responds on I2C
2. ✅ LOW side MAX31865 detected
3. ✅ HIGH side MAX31865 detected

**Missing any sensor = Board unavailable**

Example serial output:
```
Checking board availability (requires BOTH sensors):
  Board 0 - AVAILABLE (both sensors detected)
  Board 1 - UNAVAILABLE (missing HIGH side sensor)
  Board 2 - AVAILABLE (both sensors detected)
  Board 3 - UNAVAILABLE (both sensors)
```

## Register Map Reference

### ATtiny85 I2C Registers

| Address | Name | Type | Description |
|---------|------|------|-------------|
| 0x00 | REG_PWM_DUTY | R/W | PWM duty cycle (0-255) |
| 0x01 | REG_RELAY_STATE | R/W | Relay polarity (0=heat, 1=cool) |
| 0x02 | REG_STATUS | R | Status byte (bit 0 = sensor fault) |
| 0x03 | REG_SENSOR_COUNT | R | Number of DS18B20 detected |
| 0x10 | REG_TEMP_MOSFET_L | R | MOSFET temp low byte |
| 0x11 | REG_TEMP_MOSFET_H | R | MOSFET temp high byte |
| 0x12 | REG_TEMP_INDUCTOR1_L | R | Inductor 1 temp low byte |
| 0x13 | REG_TEMP_INDUCTOR1_H | R | Inductor 1 temp high byte |
| 0x14 | REG_TEMP_INDUCTOR2_L | R | Inductor 2 temp low byte |
| 0x15 | REG_TEMP_INDUCTOR2_H | R | Inductor 2 temp high byte |
| 0xFF | CMD_READ_TEMP | W | Trigger DS18B20 conversion |

Temperature format: signed 16-bit, divide by 16 for °C

Example: `0x0190` = 400 / 16 = 25.0°C

## Testing Sensors

### Test MAX31865 (Control Sensors)
Status screen shows real-time PT100 readings for enabled boards.

Expected readings at room temperature: 20-25°C

### Test ATtiny (Safety Sensors)
Status screen shows all three DS18B20 temperatures.

Expected readings at idle: Similar to ambient

### Test Emergency Fan
Simulate overheat (for testing only):
1. Lower `FAN_EMERGENCY_TEMP` in config.h to current temp
2. Recompile and upload
3. Watch for emergency activation
4. Verify fan goes to 100%
5. Verify all boards shut down
6. Restore original temperature limits

**WARNING**: Never disable safety features in production!
