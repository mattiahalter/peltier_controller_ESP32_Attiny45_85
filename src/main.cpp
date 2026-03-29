/*
 * ESP32 Peltier Controller v2.0 - Main File
 * 
 * Modular architecture with JSON settings and fixed polarity control
 */

#include <Arduino.h>
#include <Adafruit_ST7789.h>

// Project headers
#include "config.h"
#include "data_structures.h"
#include "settings_manager.h"
#include "hardware_manager.h"
#include "display_manager.h"
#include "button_manager.h"
#include "menu_handler.h"
#include "control_manager.h"

// ============================================================================
// GLOBAL OBJECTS
// ============================================================================

Adafruit_ST7789 tft = Adafruit_ST7789(TFT_CS, TFT_DC, TFT_RST);

SettingsManager settings_mgr;
HardwareManager hardware_mgr;
DisplayManager display_mgr(&tft);
ButtonManager button_mgr;
MenuHandler menu_handler(&button_mgr, &settings_mgr, nullptr);  // Control manager set later
ControlManager control_mgr(&hardware_mgr);

// ============================================================================
// GLOBAL STATE
// ============================================================================

BoardConfig boards[MAX_BOARDS];
uint8_t num_boards_detected = 0;
MenuState menu_state;
RunState run_state;

// ============================================================================
// SETUP
// ============================================================================

void setup() {
  Serial.begin(115200);
  delay(1000);

  // ============================================
  // CRITICAL: Initialize SPI bus FIRST, ONCE
  // ============================================
  SPI.begin(TFT_SCLK, MAX_SPI_MISO, TFT_MOSI, -1);  // SCK, MISO, MOSI, SS(unused)
  
  // Set all CS pins HIGH (inactive) BEFORE initializing devices
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  
  for (uint8_t i = 0; i < NUM_AVAILABLE_CS_PINS; i++) {
    pinMode(AVAILABLE_CS_PINS[i], OUTPUT);
    digitalWrite(AVAILABLE_CS_PINS[i], HIGH);
  }
  
  delay(100);  // Let everything settle
  
  Serial.println("\n=================================");
  Serial.println("ESP32 Peltier Controller v2.0");
  Serial.println("Modular with JSON Settings");
  Serial.println("=================================\n");
  
  // Initialize display first for user feedback
  Serial.println("Initializing display...");
  display_mgr.begin();
  display_mgr.showMessage("Peltier Control", "Initializing...");
  
  // Initialize buttons
  Serial.println("Initializing buttons...");
  button_mgr.begin();
  
  // Initialize settings manager (SPIFFS)
  Serial.println("Initializing settings...");
  if (!settings_mgr.begin()) {
    display_mgr.showError("SPIFFS init failed!");
    while(1) delay(1000);
  }
  
  // Create default settings file if it doesn't exist
  if (!SPIFFS.exists(DEFAULT_SETTINGS_FILE)) {
    Serial.println("Creating default settings template...");
    settings_mgr.saveDefaultSettings();
  }
  
  // Initialize hardware
  Serial.println("Initializing hardware...");
  hardware_mgr.begin();
  
  //wait for attiny to startup
  display_mgr.showMessage("Detecting", "Give Attiny45 some sime to startup...");
  delay(1000);
  // Detect boards
  display_mgr.showMessage("Detecting", "Scanning boards...");
  num_boards_detected = hardware_mgr.detectBoards(boards);
  
  if (num_boards_detected == 0) {
    display_mgr.showError("No boards detected!");
    Serial.println("ERROR: No ATtiny boards found!");
    Serial.println("Check I2C connections.");
    while(1) delay(1000);
  }
  
  Serial.print("Detected ");
  Serial.print(num_boards_detected);
  Serial.println(" boards");
  
  // Load settings from JSON BEFORE detecting MAX31865 sensors
  Serial.println("Loading settings from JSON...");
  SystemSettings sys_settings;
  if (settings_mgr.loadSettings(sys_settings)) {
    // Apply settings to detected boards
    for (uint8_t i = 0; i < num_boards_detected && i < sys_settings.num_boards; i++) {
      // Apply CS pin assignments FIRST (needed for sensor detection)
      boards[i].cs_pins[0] = sys_settings.boards[i].cs_pin_low;
      boards[i].cs_pins[1] = sys_settings.boards[i].cs_pin_high;
      
      // Apply other settings
      boards[i].temp_high_limit = sys_settings.boards[i].temp_high_limit;
      boards[i].temp_low_limit = sys_settings.boards[i].temp_low_limit;
      boards[i].delta_limit = sys_settings.boards[i].delta_limit;
      boards[i].pid_kp = sys_settings.boards[i].pid_kp;
      boards[i].pid_ki = sys_settings.boards[i].pid_ki;
      boards[i].pid_kd = sys_settings.boards[i].pid_kd;
      boards[i].manual_on = false;
      
      Serial.print("Board ");
      Serial.print(i);
      Serial.print(" at 0x");
      Serial.print(boards[i].address, HEX);
      Serial.print(": CS_Low=");
      Serial.print(boards[i].cs_pins[0]);
      Serial.print(", CS_High=");
      Serial.print(boards[i].cs_pins[1]);
      Serial.print(", Kp=");
      Serial.print(boards[i].pid_kp);
      Serial.print(", High=");
      Serial.print(boards[i].temp_high_limit);
      Serial.println("°C");
    }
  } else {
    Serial.println("Failed to load settings, using defaults from detectBoards()");
  }
  
  // Detect MAX31865 sensors (uses CS pins from settings/defaults)
  display_mgr.showMessage("Detecting", "Scanning sensors...");
  hardware_mgr.detectMAX31865Sensors(boards, num_boards_detected);
  
  // Set control manager reference in menu handler
  // (had to do this after construction because of circular dependency)
  menu_handler = MenuHandler(&button_mgr, &settings_mgr, &control_mgr);
  menu_handler.setHardwareManager(&hardware_mgr);
  
  // Initialize menu
  menu_handler.begin();
  menu_state = menu_handler.getMenuState();
  menu_state.fan_pwm=hardware_mgr.getFanSpeed();
  menu_state.fan_on=menu_state.fan_pwm>0 ? true:false;
  
  // Initialize run state
  run_state.active = false;
  run_state.start_time = 0;
  for (uint8_t i = 0; i < MAX_BOARDS; i++) {
    run_state.boards_running[i] = false;
  }
  
  delay(1000);
  
  Serial.println("\n=================================");
  Serial.println("System Ready!");
  Serial.println("=================================");
  Serial.print("Boards detected: ");
  Serial.println(num_boards_detected);
  Serial.println("Navigate using buttons");
  Serial.println("Serial monitor at 115200 baud");
  Serial.println();
  
  // Draw initial screen
  display_mgr.drawMainMenu(menu_state);
}

// ============================================================================
// MAIN LOOP
// ============================================================================

void loop() {
  static unsigned long last_sensor_read = 0;
  static unsigned long last_attiny_read = 0;
  static unsigned long last_pid_update = 0;
  static unsigned long last_safety_check = 0;
  static unsigned long last_display_update = 0;
  
  unsigned long now = millis();
  bool button_pressed = false;

  // Read MAX31865 sensors every 1 second (for control)
  if (now - last_sensor_read >= SENSOR_READ_INTERVAL) {
    last_sensor_read = now;
    hardware_mgr.readAllMAX31865Sensors(boards, num_boards_detected);
  }
  
  // Read ATtiny sensors every 5 seconds (for safety monitoring)
  if (now - last_attiny_read >= SENSOR_READ_INTERVAL_ATTINY) {
    last_attiny_read = now;
    hardware_mgr.readAllATtinySensors(boards, num_boards_detected);
    
    // Check ATtiny sensors and manage emergency fan
    control_mgr.checkATtinySafety(boards, num_boards_detected, run_state);
  }
  
  // Update PID control every 500ms (only when running)
  if (run_state.active && now - last_pid_update >= PID_UPDATE_INTERVAL) {
    last_pid_update = now;
    control_mgr.updatePID(boards, num_boards_detected, run_state);
  }
  
  // Safety check every 2 seconds (checks MAX31865 limits)
  if (now - last_safety_check >= SAFETY_CHECK_INTERVAL) {
    last_safety_check = now;
    bool emergency = control_mgr.checkSafety(boards, num_boards_detected, run_state);
    
    if (emergency) {
      // Emergency shutdown occurred, return to main menu
      menu_state.current_screen = MENU_MAIN;
      menu_state.selected_item = 0;
      display_mgr.showError("EMERGENCY STOP!");
      delay(1500); // Reduced from 2000ms
      display_mgr.drawMainMenu(menu_state);
    }
  }
  

  
  // Handle button input
  button_mgr.update();
  bool reset=false;
  if(button_mgr.isEnterPressedRepeat())
  {

    display_mgr.reset();
    //display_mgr.begin();

    //display_mgr.drawMainMenu(menu_state);
    reset=true;

  }
  // Check if any button was pressed (without consuming flags)
  if (button_mgr.anyButtonPressed() || reset) {
    button_pressed = true;  // ← SET FLAG

    // Handle menu navigation
    if(!reset)
    {
      menu_handler.handleInput(menu_state, boards, num_boards_detected, run_state);
    }
    // Redraw screen after input
    switch (menu_state.current_screen) {
      case MENU_MAIN:
        display_mgr.drawMainMenu(menu_state);
        break;
      case MENU_SETTINGS:
        display_mgr.drawSettingsMenu(menu_state);
        break;
      case MENU_SETTINGS_MANUAL:
        display_mgr.drawSettingsManualMenu(menu_state, boards, num_boards_detected);
        break;
      case MENU_SETTINGS_BOARD:
        display_mgr.drawSettingsBoardMenu(menu_state, boards, num_boards_detected);
        break;
      case MENU_SETTINGS_MAX:
        display_mgr.drawSettingsMaxMenu(menu_state, boards, num_boards_detected);
        break;
      case MENU_SETTINGS_PID:
        display_mgr.drawSettingsPIDMenu(menu_state, boards, num_boards_detected);
        break;
      case MENU_SETTINGS_CS_PINS:
        display_mgr.drawSettingsCSPinMenu(menu_state, boards, num_boards_detected);
        break;
      case MENU_STATUS:
        if (menu_state.status_show_roms) {
          display_mgr.drawStatusROMScreen(menu_state, boards, num_boards_detected);
        } else {
          display_mgr.drawStatusScreen(menu_state, boards, num_boards_detected);
        }
        break;
      case MENU_RUN_CONFIG:
        display_mgr.drawRunConfigScreen(menu_state, boards, num_boards_detected);
        break;
      case MENU_RUN_ACTIVE:
        display_mgr.drawRunActiveScreen(menu_state, run_state, boards, num_boards_detected);
        break;
    }
  }
  // Update display periodically (ONLY if no button was pressed)
  if (!button_pressed && now - last_display_update >= DISPLAY_UPDATE_INTERVAL) {
    last_display_update = now;
    
    // Use partial updates for smooth display without flicker
    if (menu_state.current_screen == MENU_STATUS && !menu_state.status_show_roms) {
      // Status screen: slower updates (500ms) since not time-critical
      // Only update when showing temps, not ROMs (ROMs are static)
      static unsigned long last_status_update = 0;
      if (now - last_status_update >= DISPLAY_UPDATE_INTERVAL_STATUS) {
        last_status_update = now;
        display_mgr.updateStatusTemperatures(menu_state, boards);
      }
    } else if (run_state.active && menu_state.current_screen == MENU_RUN_ACTIVE) {
      // Run screen: fast updates (200ms) for responsive control monitoring
      display_mgr.updateRunActiveData(menu_state, run_state, boards, num_boards_detected);
    }
  }
  
  delay(10);
}
