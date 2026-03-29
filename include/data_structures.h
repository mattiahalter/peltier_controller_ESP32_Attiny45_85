/*
 * Data Structures
 * Core data types used throughout the application
 */

#ifndef DATA_STRUCTURES_H
#define DATA_STRUCTURES_H

#include <Arduino.h>

// ============================================================================
// ENUMERATIONS
// ============================================================================

enum MenuScreen {
  MENU_MAIN,
  MENU_SETTINGS,
  MENU_SETTINGS_BOARD,
  MENU_SETTINGS_MANUAL,
  MENU_SETTINGS_MAX,
  MENU_SETTINGS_PID,
  MENU_SETTINGS_CS_PINS,
  MENU_STATUS,
  MENU_RUN_CONFIG,
  MENU_RUN_ACTIVE
};

enum ControlMode {
  MODE_HEATING = 0,
  MODE_COOLING = 1
};

// ============================================================================
// BOARD CONFIGURATION
// ============================================================================

struct BoardConfig {
  // Hardware
  uint8_t address;           // I2C address (0x20-0x23)
  bool enabled;              // Is this board detected
  uint8_t attiny_sensors;    // Number of DS18B20 sensors on ATtiny
  bool max_detected[2];      // Which MAX31865 sensors are detected
  int8_t cs_pins[2];         // CS pin assignments: [0]=Low side, [1]=High side (-1 = unassigned)
  
  // Safety limits
  float temp_high_limit;
  float temp_low_limit;
  float delta_limit;
  
  // Current state
  uint8_t pwm_duty;          // PWM duty cycle (0-255)
  bool relay_reversed;       // false=heating, true=cooling
  uint8_t status;            // ATtiny status byte
  
  // Temperature readings
  float temp_attiny[3];      // ATtiny DS18B20 safety sensors: [0]=MOSFET, [1]=Inductor1, [2]=Inductor2
  float temp_max[2];         // MAX31865 PT100 control sensors: [0]=Low side, [1]=High side
  
  // ROM addresses from ATtiny sensors
  uint8_t rom_attiny[3][8];  // ROM addresses for each ATtiny sensor [sensor][byte]
  
  // Control settings (per-run configuration)
  bool control_enabled;      // Is this board being controlled in current run
  float target_temp;         // Target temperature
  uint8_t control_sensor;    // Which MAX31865 to use (0=low, 1=high)
  ControlMode control_mode;  // Heating or cooling (fixed for entire run)
  
  // PID state
  float pid_kp, pid_ki, pid_kd;
  float pid_integral;
  float pid_last_error;
  unsigned long pid_last_time;

  //manual settings
  int8_t manual_pwm;
  bool manual_polarity;
  bool manual_on;
};

// ============================================================================
// MENU STATE
// ============================================================================

struct MenuState {
  MenuScreen current_screen;
  uint8_t selected_item;
  uint8_t selected_board;
  bool in_edit_mode;
  bool status_show_roms;  // false = temps, true = ROMs
  bool editing_cs_high;   // false = editing LOW side, true = editing HIGH side
  uint8_t fan_pwm;
  bool fan_on;
  unsigned long last_activity;
};

// ============================================================================
// RUN STATE
// ============================================================================

struct RunState {
  bool active;
  unsigned long start_time;
  bool boards_running[4];  // MAX_BOARDS
};

// ============================================================================
// BUTTON STATE
// ============================================================================

struct ButtonState {
  bool left, right, up, down, enter;
  bool left_pressed, right_pressed, up_pressed, down_pressed, enter_pressed;
  bool enter_repeat;
  unsigned long last_press[5];
  unsigned long repeat_time[5];
};

// ============================================================================
// SETTINGS STRUCTURE (for JSON)
// ============================================================================

struct BoardSettings {
  uint8_t address;
  int8_t cs_pin_low;
  int8_t cs_pin_high;
  float temp_high_limit;
  float temp_low_limit;
  float delta_limit;
  float pid_kp;
  float pid_ki;
  float pid_kd;
  int8_t manual_pwm;
  bool manual_polarity;

};

struct SystemSettings {
  BoardSettings boards[4];  // MAX_BOARDS
  uint8_t num_boards;
};

#endif // DATA_STRUCTURES_H
