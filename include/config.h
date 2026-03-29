/*
 * Configuration Header
 * Hardware pin definitions and system constants
 */

 #ifndef CONFIG_H
 #define CONFIG_H
 
 #include <Arduino.h>
 
 // ============================================================================
 // PIN DEFINITIONS
 // ============================================================================
 
 // SPI for MAX31865 (shared)
 #define MAX_SPI_SCLK  18
 #define MAX_SPI_MISO  19
 #define MAX_SPI_MOSI  23
 
 // MAX31865 Chip Select pins
 #define MAX_CS_1      5   // Board 1 - Low side
 #define MAX_CS_2      33  // Board 1 - High side (safe pin, swapped with fan)
 #define MAX_CS_3      13  // Board 2 - Low side
 #define MAX_CS_4      14  // Board 2 - High side
 #define MAX_CS_5      16  // Board 3 - Low side
 #define MAX_CS_6      17  // Board 3 - High side
 #define MAX_CS_7      25  // Board 4 - Low side
 #define MAX_CS_8      26  // Board 4 - High side
 
 // Available CS pins for configuration
 const int8_t AVAILABLE_CS_PINS[] = {5, 33, 13, 14, 16, 17, 25, 26};
 #define NUM_AVAILABLE_CS_PINS 8
 
 // I2C for ATtiny boards
 #define I2C_SDA       21
 #define I2C_SCL       22
 #define I2C_FREQ      50000  // 50kHz for reliability
 
 // TFT Display (ST7789)
 #define TFT_CS        15
 #define TFT_DC        2
 #define TFT_RST       4
 #define TFT_MOSI      23  // Shared with MAX31865
 #define TFT_SCLK      18  // Shared with MAX31865
 #define TFT_BLK       32  // Backlight
 
 // Buttons (Active LOW)
 #define BTN_LEFT      36 //27  // Regular GPIO with internal pullup
 #define BTN_RIGHT     35 //34  // Input-only, external pullup
 #define BTN_UP        27 //35  // Input-only, external pullup
 #define BTN_DOWN      34 //36  // Input-only, external pullup (VP)
 #define BTN_ENTER     39  // Input-only, external pullup (VN)
 
 // Fan Control (4-wire PWM fan)
 #define FAN_PWM       12  // PWM output to fan - GPIO12 strapping pin, set low at boot
 #define FAN_TACH      -1  // Optional: Tachometer input (green wire, set GPIO if used)
 
 // ============================================================================
 // SYSTEM CONSTANTS
 // ============================================================================
 
 #define MAX_BOARDS           4
 #define MAX_SENSORS_PER_BOARD 2
 #define TOTAL_MAX_SENSORS    8
 
 // ATtiny85 Register addresses (3 DS18B20 safety sensors)
 #define REG_PWM_DUTY         0x00
 #define REG_RELAY_STATE      0x01
 #define REG_STATUS           0x02
 #define REG_SENSOR_COUNT     0x03
 #define REG_TEMP_MOSFET_L    0x10  // Sensor 1: Power MOSFET (low byte)
 #define REG_TEMP_MOSFET_H    0x11  // Sensor 1: Power MOSFET (high byte)
 #define REG_TEMP_INDUCTOR1_L 0x12  // Sensor 2: Inductor 1 (low byte)
 #define REG_TEMP_INDUCTOR1_H 0x13  // Sensor 2: Inductor 1 (high byte)
 #define REG_TEMP_INDUCTOR2_L 0x14  // Sensor 3: Inductor 2 (low byte)
 #define REG_TEMP_INDUCTOR2_H 0x15  // Sensor 3: Inductor 2 (high byte)
 #define CMD_READ_TEMP        0xFF
 #define REG_ROM_MOSFET 0x08
 #define REG_ROM_INDUCTOR1 0x18
 #define REG_ROM_INDUCTOR2 0x28
 
 // PT100 parameters (MAX31865 for control)
 #define RREF      430.0   // Reference resistor (430 ohm for PT100)
 #define RNOMINAL  100.0   // PT100 nominal resistance at 0Â°C
 
 #define COLOR_GREEN1  0x4c88 //#4a9242 (Maigrün,RAL 6017)
 #define COLOR_GREEN2  46600 //#B3C43E (Fasergrün,RAL 6039)
 #define COLOR_GREEN3  0x8cce //#8A9977 (blassgrün, RAL6021)
 #define COLOR_GRAY  0x2986 //#293133 (Anthrazitgrau,RAL 7016)

 // Display colors
 #define COLOR_BG      ST77XX_BLACK
 #define COLOR_TEXT    0xde13 //#DDC49B (elfenbein, RAL 1014)
 #define COLOR_HEADER  COLOR_GREEN1 //0x3a6d //#384E6F (VioletBlau RAL5000)
 #define COLOR_ACTIVE  COLOR_GREEN2
 #define COLOR_WARNING 0xf4c4//#F99A1D (yellow, RAL1033)
 #define COLOR_ERROR   0x7904 //#791f24 (Pantone, RAL3011)
 #define COLOR_SELECT  0x3b11 //#38618c (Blue RAL5007)
 
 // Timing
 #define SENSOR_READ_INTERVAL        1000   // 1 second - MAX31865 (control sensors)
 #define SENSOR_READ_INTERVAL_ATTINY 5000   // 5 seconds - ATtiny safety sensors
 #define PID_UPDATE_INTERVAL         500    // 500ms
 #define SAFETY_CHECK_INTERVAL       2000   // 2 seconds
 #define DISPLAY_UPDATE_INTERVAL     200    // 200ms - active run screen
 #define DISPLAY_UPDATE_INTERVAL_STATUS 500 // 500ms - status screen (slower updates)
 
 // Fan control
 #define FAN_PWM_FREQ            25000  // 25kHz PWM frequency (standard for PC fans)
 #define FAN_PWM_RESOLUTION      8      // 8-bit resolution (0-255)
 #define FAN_PWM_CHANNEL         0      // LEDC channel 0
 #define FAN_MIN_SPEED           30     // Minimum fan speed (% to prevent stall)
 #define FAN_MAX_SPEED           100    // Maximum fan speed (%)
 #define FAN_EMERGENCY_SPEED     100    // Emergency cooling speed
 #define FAN_EMERGENCY_TEMP      80.0   // ATtiny temp that triggers emergency fan
 #define FAN_EMERGENCY_RESET     60.0   // Temp below which emergency mode resets
 
 // Button debouncing
 #define DEBOUNCE_TIME 50
 #define REPEAT_TIME   500
 #define REPEAT_RATE   100
 
 // File paths
 #define SETTINGS_FILE "/settings.json"
 #define DEFAULT_SETTINGS_FILE "/default_settings.json"
 
 #endif // CONFIG_H