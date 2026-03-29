# ESP32 Peltier Controller - Agent Guidelines

## Build, Lint, and Test Commands

### Build Commands
```bash
# Build the project
pio run

# Build with debug flags
pio run -e esp32dev_debug

# Build for release
pio run -e esp32dev_release

# Build and upload
pio run --target upload

# Build and upload file system
pio run --target uploadfs

# Monitor serial output
pio device monitor

# Erase flash
pio run --target erase
```

### Testing
This project uses PlatformIO for building and testing. Unit tests are not currently implemented but should be added following PlatformIO conventions.

To run a single test (if implemented):
```bash
# Test specific module using PlatformIO test runner
pio test
# or for specific test file
pio test --test pattern <file_pattern>
```

## Code Style Guidelines

### C++ Style
- Follow Arduino C++ conventions
- Use camelCase for variables and functions
- Use UPPER_CASE for constants and macros
- Use PascalCase for classes and structs
- All header files must have include guards

### File Structure
- Header files in `include/` directory
- Implementation files in `src/` directory
- All modules should be modular and self-contained

### Naming Conventions
- Variables: camelCase (e.g., `temperature`, `controlMode`)
- Functions: camelCase (e.g., `updateDisplay`, `readSensors`)
- Constants: UPPER_CASE (e.g., `MAX_TEMP`, `DEFAULT_K_P`)
- Classes: PascalCase (e.g., `DisplayManager`, `SettingsManager`)
- File names: snake_case (e.g., `display_manager.h`)

### Code Organization
- Include header files in the following order:
  1. System headers
  2. Library headers
  3. Project headers

### Error Handling
- Use try/catch blocks for critical operations
- Validate all inputs to functions
- Check return values from hardware operations
- Log errors using Serial.print at debug level

### Memory Management
- Avoid dynamic memory allocation (new/delete)
- Use stack allocation when possible
- Be mindful of heap usage on ESP32
- Prefer static arrays over dynamic ones

### ESP32 Specific Guidelines
- Use `#ifdef ESP32` for ESP32-specific code
- Prefer `yield()` in long-running loops
- Use `millis()` for non-blocking delays
- Implement proper watchdog usage

### JSON Handling
- Use ArduinoJson library for all JSON operations
- Validate JSON structure before parsing
- Handle JSON parse errors gracefully

### Hardware Interactions
- Initialize all hardware in setup() function
- Check I2C/SPI connections before operations
- Implement retry logic for unreliable hardware

### Code Formatting
- 2-space indentation (no tabs)
- No trailing whitespace
- Function declarations should have 1 space between function name and parentheses
- All code should compile with Arduino IDE C++17 support

### Documentation
- Document all public functions with doxygen-style comments
- Use descriptive variable names
- Add comments for complex logic
- Document hardware pin assignments in config.h

## Additional Configuration

### Libraries Used
- Adafruit GFX Library
- Adafruit ST7789 Library
- Adafruit MAX31865 Library
- ArduinoJson
- Adafruit BusIO

### Debugging
- Use `CORE_DEBUG_LEVEL=3` for development
- Use `CORE_DEBUG_LEVEL=5` for verbose debugging
- All debug output uses Serial

### Version Control
- Follow semantic versioning
- Commit message format: "type(scope): description"
- Types: feat, fix, docs, style, refactor, test, chore

### CI/CD
- PlatformIO build system
- No automated testing implemented yet

### Security
- No external secrets or credentials stored in code
- All configuration stored in SPIFFS as JSON
- Emergency shutdown sets PWM to 0 (no polarity reversal)

### Performance
- Minimize heap usage
- Avoid blocking operations
- Use efficient data structures
- Optimize for flash memory usage

### Testing Approach
- Manual verification of hardware interactions
- Serial output for runtime diagnostics
- Test safety features with proper environmental controls

### Code Review
- All changes must compile with no warnings
- Hardware interactions verified through testing
- Memory usage checked using PlatformIO build reports

### Special Considerations for This Project

#### Fixed Polarity Control
This project implements fixed polarity control during each run:
1. At Run Start: User selects HEATING or COOLING mode
2. During Run: Relay polarity is SET ONCE and never changes
3. PID Control: Only adjusts PWM duty cycle (0-100%)
4. Overshoot Handling: If temperature overshoots, PWM goes to 0% (system coasts)
5. Safety Shutdown: Simply sets PWM to 0%, does NOT reverse polarity

#### Hardware Pin Management
- SPI bus is shared between MAX31865 sensors and TFT display
- CS pins for MAX31865 sensors are managed carefully to avoid conflicts
- I2C bus for ATtiny boards uses 4.7kΩ pullups to 3.3V
- Buttons use external pullups except for GPIO 27 which has internal pullup

#### Memory Constraints
- All data structures are designed to minimize heap usage
- Static arrays are preferred over dynamic allocation
- SPIFFS is used for persistent settings storage
- Fan control uses LEDC channels for efficient PWM generation

#### Safety Features
- Emergency shutdown sets PWM to 0% (no polarity reversal)
- Temperature limits enforced for all sensors
- ATtiny safety sensors monitored every 5 seconds
- MAX31865 sensors checked every 1 second for control