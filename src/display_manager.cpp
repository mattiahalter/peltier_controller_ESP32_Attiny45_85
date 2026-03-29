/*
 * Display Manager Implementation
 */

#include "display_manager.h"

DisplayManager::DisplayManager(Adafruit_ST7789* tft) : tft(tft) {}



void DisplayManager::begin() {
  // DO NOT call SPI.begin() here - it's already initialized in setup()
  
  // Initialize backlight
  pinMode(TFT_BLK, OUTPUT);
  digitalWrite(TFT_BLK, HIGH);
  
  // Ensure CS is set as output (should already be done in setup)
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  delay(10);
  
  // Initialize display
  tft->init(170, 320);
  tft->setRotation(1);
  tft->fillScreen(COLOR_BG);
}

void DisplayManager::clearScreen() {
  tft->fillScreen(COLOR_BG);
}

void DisplayManager::drawHeader(const char* title) {
  tft->setTextColor(COLOR_HEADER);
  tft->setTextSize(2);
  tft->setCursor(10, 5);
  tft->println(title);
}
void DisplayManager::reset() {
  Serial.println("\n=================================");
  Serial.print("Display manager error: ");
  Serial.println(tft->getWriteError());
  Serial.println("=================================");
  
  // Ensure CS is HIGH before reset
  digitalWrite(TFT_CS, HIGH);
  delay(10);
  
  // Hardware reset
  digitalWrite(TFT_RST, LOW);
  delay(20);  // Increased from 10ms
  digitalWrite(TFT_RST, HIGH);
  delay(200); // Increased from 150ms
  
  // Reinitialize
  tft->init(170, 320);
  tft->setRotation(1);
  
  // Clear any write errors
  tft->getWriteError();  // Reading clears the error flag
}
void DisplayManager::drawMenuItem(int8_t x,uint8_t y, const char* text, bool selected, bool editing) {
  if(x==-1)
  {
    tft->setCursor(10, y);
  }
  else
  {
    tft->setCursor(x, y);
  }
  
  if (editing) {
    tft->setTextColor(COLOR_ACTIVE);
    tft->print("* ");
  } else if (selected) {
    tft->setTextColor(COLOR_SELECT);
    tft->print("> ");
  } else {
    tft->setTextColor(COLOR_TEXT);
    tft->print("  ");
  }
  
  tft->println(text);
}

void DisplayManager::drawTemperature(uint8_t x, uint8_t y, float temp, float limit_high, float limit_low) {
  tft->setCursor(x, y);
  
  if (temp > limit_high) {
    tft->setTextColor(COLOR_ERROR);
  } else if (temp > limit_high - 10) {
    tft->setTextColor(COLOR_WARNING);
  } else if (temp < limit_low) {
    tft->setTextColor(COLOR_ERROR);
  } else {
    tft->setTextColor(COLOR_ACTIVE);
  }
  
  tft->print(temp, 1);
  tft->print("C");
}

void DisplayManager::showMessage(const char* title, const char* message) {
  clearScreen();
  drawHeader(title);
  
  tft->setTextSize(1);
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(10, 40);
  tft->println(message);
}

void DisplayManager::showError(const char* error) {
  clearScreen();
  
  tft->setTextColor(COLOR_ERROR);
  tft->setTextSize(2);
  tft->setCursor(10, 10);
  tft->println("ERROR");
  
  tft->setTextSize(1);
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(10, 40);
  tft->println(error);
}

void DisplayManager::drawMainMenu(const MenuState& menu) {
  clearScreen();
  drawHeader("Main Menu");
  
  tft->setTextSize(2);
  const char* items[] = {"Settings", "Status", "Run"};
  
  for (uint8_t i = 0; i < 3; i++) {
    drawMenuItem(-1, 50 + i * 30, items[i], i == menu.selected_item, false);
  }
  
  // Footer info
  tft->setTextSize(1);
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(10, 150);
  tft->println("v2.0 - Peltier Control");
}

void DisplayManager::drawSettingsMenu(const MenuState& menu) {
  clearScreen();
  drawHeader("Settings");
  
  tft->setTextSize(1);
  const char* items[] = {"Board Addresses", "CS Pin Assignment", "Temp Limits", "PID Settings","Manual Mode", "Back"};
  
  for (uint8_t i = 0; i < 6; i++) {
    drawMenuItem(-1, 40 + i * 20, items[i], i == menu.selected_item, false);
  }
}

void DisplayManager::drawSettingsBoardMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("Board Addresses");
  
  tft->setTextSize(1);
  for (uint8_t i = 0; i < num_boards; i++) {
    char buf[32];
    sprintf(buf, "Board %d: 0x%02X", i, boards[i].address);
    
    drawMenuItem(-1,
                40 + i * 20, buf, 
                 i == menu.selected_item && !menu.in_edit_mode,
                 i == menu.selected_board && menu.in_edit_mode);
  }
  
  // Back option
  drawMenuItem(-1,40 + num_boards * 20, "Back", 
               menu.selected_item == num_boards && !menu.in_edit_mode, false);
  
  if (menu.in_edit_mode) {
    tft->setCursor(10, 150);
    tft->setTextColor(COLOR_WARNING);
    tft->println("UP/DOWN: Change");
    tft->setCursor(10, 160);
    tft->println("ENTER: Save");
  }
}
void DisplayManager::drawSettingsManualMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("Board Manual Control");
  
  tft->setTextSize(1);
  uint8_t y = 35;

  for (uint8_t board = 0; board < num_boards; board++) {
     // Board header
     tft->setCursor(5, y);
     tft->setTextColor(COLOR_TEXT);
     tft->print("Board ");
     tft->print(board);
     tft->println(":");
     y += 12;
     
     // PWM
     char buf[32];
     sprintf(buf, "PWM: %i", boards[board].manual_pwm);
     drawMenuItem(-1, y, buf, 
                  menu.selected_item == board * 3 && !menu.in_edit_mode,
                  menu.selected_item == board * 3 && menu.in_edit_mode);
     y += 12;
     
     // Polarity
     sprintf(buf, "Polarity: %s", boards[board].manual_polarity == MODE_HEATING ? "HEAT" : "COOL");
     drawMenuItem(-1, y, buf, 
                  menu.selected_item == board * 3 + 1 && !menu.in_edit_mode,
                  menu.selected_item == board * 3 + 1 && menu.in_edit_mode);
     y += 12;
     
     // Output
     sprintf(buf, "Output (DANGER): %s", boards[board].manual_on== 1 ? "ON" : "OFF");
     drawMenuItem(-1, y, buf, 
                  menu.selected_item == board * 3 + 2, false);
     y += 15;
  }
  
  char buf[32];
   // Fan pwm
   sprintf(buf, "Fan PWM: %i", menu.fan_pwm);
   drawMenuItem(5, y, buf, 
                menu.selected_item == num_boards * 3 && !menu.in_edit_mode,
                menu.selected_item == num_boards * 3 && menu.in_edit_mode);
   y += 12;
   
   // Fan Output
   sprintf(buf, "Output: %s", menu.fan_on== 1 ? "ON" : "OFF");
   drawMenuItem(5, y, buf, 
                menu.selected_item == num_boards * 3 + 1, false);
   y += 15;
  
  // Back option
  drawMenuItem(-1, y, "Back", menu.selected_item == num_boards * 3+2, false);

  if (menu.in_edit_mode) {
    tft->setCursor(10, 150);
    tft->setTextColor(COLOR_WARNING);
    tft->println("UP/DOWN: Change");
    tft->setCursor(10, 160);
    tft->println("ENTER: Save");
  }
}

void DisplayManager::drawSettingsMaxMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("Temp Limits");
  
  tft->setTextSize(1);
  uint8_t y = 35;
  
  for (uint8_t board = 0; board < num_boards; board++) {
    // Board header
    tft->setCursor(5, y);
    tft->setTextColor(COLOR_TEXT);
    tft->print("Board ");
    tft->print(board);
    tft->println(":");
    y += 12;
    
    // High limit
    char buf[32];
    sprintf(buf, "High: %.1fC", boards[board].temp_high_limit);
    drawMenuItem(-1, y, buf, 
                 menu.selected_item == board * 3 && !menu.in_edit_mode,
                 menu.selected_item == board * 3 && menu.in_edit_mode);
    y += 12;
    
    // Low limit
    sprintf(buf, "Low:  %.1fC", boards[board].temp_low_limit);
    drawMenuItem(-1, y, buf, 
                 menu.selected_item == board * 3 + 1 && !menu.in_edit_mode,
                 menu.selected_item == board * 3 + 1 && menu.in_edit_mode);
    y += 12;
    
    // Delta limit
    sprintf(buf, "Delta:%.1fC", boards[board].delta_limit);
    drawMenuItem(-1, y, buf, 
                 menu.selected_item == board * 3 + 2 && !menu.in_edit_mode,
                 menu.selected_item == board * 3 + 2 && menu.in_edit_mode);
    y += 15;
  }
  
  // Back option
  drawMenuItem(-1, y, "Back", menu.selected_item == num_boards * 3, false);
  
  if (menu.in_edit_mode) {
    tft->setCursor(200, 150);
    tft->setTextColor(COLOR_WARNING);
    tft->setTextSize(1);
    tft->println("EDIT");
  }
}

void DisplayManager::drawSettingsPIDMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("PID Settings");
  
  tft->setTextSize(1);
  uint8_t y = 35;
  
  for (uint8_t board = 0; board < num_boards; board++) {
    // Board header
    tft->setCursor(5, y);
    tft->setTextColor(COLOR_TEXT);
    tft->print("Board ");
    tft->print(board);
    tft->println(":");
    y += 12;
    
    // Kp
    char buf[32];
    sprintf(buf, "Kp: %.2f", boards[board].pid_kp);
    drawMenuItem(-1, y, buf, 
                 menu.selected_item == board * 3 && !menu.in_edit_mode,
                 menu.selected_item == board * 3 && menu.in_edit_mode);
    y += 12;
    
    // Ki
    sprintf(buf, "Ki: %.2f", boards[board].pid_ki);
    drawMenuItem(-1, y, buf, 
                 menu.selected_item == board * 3 + 1 && !menu.in_edit_mode,
                 menu.selected_item == board * 3 + 1 && menu.in_edit_mode);
    y += 12;
    
    // Kd
    sprintf(buf, "Kd: %.2f", boards[board].pid_kd);
    drawMenuItem(-1, y, buf, 
                 menu.selected_item == board * 3 + 2 && !menu.in_edit_mode,
                 menu.selected_item == board * 3 + 2 && menu.in_edit_mode);
    y += 15;
  }
  
  // Back option
  drawMenuItem(-1, y, "Back", menu.selected_item == num_boards * 3, false);
  
  if (menu.in_edit_mode) {
    tft->setCursor(200, 150);
    tft->setTextColor(COLOR_WARNING);
    tft->setTextSize(1);
    tft->println("EDIT");
  }
}

void DisplayManager::drawSettingsCSPinMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("CS Pin Assignment");
  
  tft->setTextSize(1);
  uint8_t y = 35;
  uint8_t item_count = 0;
  
  for (uint8_t board = 0; board < num_boards; board++) {
    // Board header
    tft->setCursor(5, y);
    tft->setTextColor(COLOR_TEXT);
    tft->print("Board ");
    tft->print(board);
    tft->println(":");
    y += 12;
    
    // LOW side CS pin
    char buf[32];
    if (boards[board].cs_pins[0] >= 0) {
      sprintf(buf, "LOW:  GPIO%d", boards[board].cs_pins[0]);
    } else {
      sprintf(buf, "LOW:  Not set");
    }
    drawMenuItem(-1, y, buf, 
                 item_count == menu.selected_item && !menu.in_edit_mode,
                 item_count == menu.selected_item && menu.in_edit_mode && !menu.editing_cs_high);
    y += 12;
    item_count++;
    
    // HIGH side CS pin
    if (boards[board].cs_pins[1] >= 0) {
      sprintf(buf, "HIGH: GPIO%d", boards[board].cs_pins[1]);
    } else {
      sprintf(buf, "HIGH: Not set");
    }
    drawMenuItem(-1, y, buf, 
                 item_count == menu.selected_item && !menu.in_edit_mode,
                 item_count == menu.selected_item && menu.in_edit_mode && menu.editing_cs_high);
    y += 15;
    item_count++;
  }
  
  // Back option
  drawMenuItem(-1, y, "Back", menu.selected_item == num_boards * 2, false);
  
  if (menu.in_edit_mode) {
    tft->setCursor(5, 155);
    tft->setTextColor(COLOR_WARNING);
    tft->setTextSize(1);
    tft->println("UP/DN: Change  ENTER: Save");
    tft->setCursor(5, 165);
    tft->println("Note: -1 = Unassigned");
  }
}

void DisplayManager::drawStatusScreen(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("Status");
  
  if (menu.selected_item >= num_boards) return;
  
  uint8_t board = menu.selected_item;
  tft->setTextSize(1);
  
  // Board header
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(5, 30);
  tft->print("Board ");
  tft->print(board);
  tft->print(" (0x");
  tft->print(boards[board].address, HEX);
  tft->print(")");
  
  // Board status
  tft->setCursor(140, 30);
  if (boards[board].enabled) {
    tft->setTextColor(COLOR_ACTIVE);
    tft->print("AVAILABLE");
  } else {
    tft->setTextColor(COLOR_ERROR);
    tft->print("UNAVAILABLE");
  }
  
  // Left column - ATtiny sensors
  uint8_t y_left = 50;
  tft->setCursor(5, y_left);
  tft->setTextColor(COLOR_HEADER);
  tft->println("ATtiny Safety:");
  y_left += 12;
  
  const char* names[] = {"MOSFET:", "Ind L1:", "Ind L2:"};
  for (uint8_t i = 0; i < 3; i++) {
    tft->setCursor(5, y_left);
    tft->setTextColor(COLOR_TEXT);
    tft->print(names[i]);
    
    drawTemperature(60, y_left, boards[board].temp_attiny[i], 
                   boards[board].temp_high_limit, boards[board].temp_low_limit);
    y_left += 12;
  }
  
  // Right column - MAX31865 sensors
  uint8_t y_right = 50;
  tft->setCursor(165, y_right);
  tft->setTextColor(COLOR_HEADER);
  tft->println("PT100 Control:");
  y_right += 12;
  
  for (uint8_t i = 0; i < 2; i++) {
    tft->setCursor(165, y_right);
    tft->setTextColor(COLOR_TEXT);
    tft->print(i == 0 ? "Low: " : "High:");
    
    if (boards[board].max_detected[i]) {
      drawTemperature(210, y_right, boards[board].temp_max[i], 
                     boards[board].temp_high_limit, boards[board].temp_low_limit);
    } else {
      tft->setCursor(210, y_right);
      tft->setTextColor(COLOR_ERROR);
      tft->print("N/A");
    }
    y_right += 12;
  }
  
  // Control section - bottom, two columns
  uint8_t y_control = 110;
  
  // Left: PWM
  tft->setCursor(5, y_control);
  tft->setTextColor(COLOR_HEADER);
  tft->print("PWM: ");
  tft->setTextColor(COLOR_TEXT);
  tft->print((uint16_t)boards[board].pwm_duty * 100 / 255);
  tft->print("%");
  
  // Right: Relay
  tft->setCursor(165, y_control);
  tft->setTextColor(COLOR_HEADER);
  tft->print("Mode: ");
  tft->setTextColor(COLOR_TEXT);
  tft->print(boards[board].relay_reversed ? "COOL" : "HEAT");
  
  // Navigation hint at bottom
  tft->setTextSize(1);
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(5, 160);
  tft->print("LEFT:Back RIGHT:ROMs UP/DN:Board");
}

void DisplayManager::drawStatusROMScreen(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("ROM Addresses");
  
  if (menu.selected_item >= num_boards) return;
  
  uint8_t board = menu.selected_item;
  tft->setTextSize(1);
  
  // Board header
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(5, 30);
  tft->print("Board ");
  tft->print(board);
  tft->print(" (0x");
  tft->print(boards[board].address, HEX);
  tft->print(")");
  
  // Display ROM addresses for each sensor
  uint8_t y = 50;
  const char* names[] = {"MOSFET:", "Ind L1:", "Ind L2:"};
  
  for (uint8_t sensor = 0; sensor < 3; sensor++) {
    tft->setCursor(5, y);
    tft->setTextColor(COLOR_HEADER);
    tft->print(names[sensor]);
    y += 12;
    
    // Check if ROM is valid (not all zeros)
    bool rom_valid = false;
    for (uint8_t i = 0; i < 8; i++) {
      if (boards[board].rom_attiny[sensor][i] != 0) {
        rom_valid = true;
        break;
      }
    }
    
    if (rom_valid) {
      // Display ROM in two lines (4 bytes each)
      tft->setCursor(10, y);
      tft->setTextColor(COLOR_TEXT);
      for (uint8_t i = 0; i < 4; i++) {
        if (boards[board].rom_attiny[sensor][i] < 0x10) tft->print("0");
        tft->print(boards[board].rom_attiny[sensor][i], HEX);
        if (i < 3) tft->print(" ");
      }
      y += 10;
      
      tft->setCursor(10, y);
      for (uint8_t i = 4; i < 8; i++) {
        if (boards[board].rom_attiny[sensor][i] < 0x10) tft->print("0");
        tft->print(boards[board].rom_attiny[sensor][i], HEX);
        if (i < 7) tft->print(" ");
      }
      y += 15;
    } else {
      tft->setCursor(10, y);
      tft->setTextColor(COLOR_ERROR);
      tft->print("No sensor");
      y += 15;
    }
  }
  
  // Navigation hint
  tft->setTextSize(1);
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(5, 160);
  tft->print("LEFT:Temps RIGHT:ROMs UP/DN:Board");
}

void DisplayManager::updateStatusTemperatures(const MenuState& menu, const BoardConfig* boards) {
  // Only update the temperature values, not the entire screen
  // This prevents flicker by only redrawing what changed
  
  uint8_t board = menu.selected_item;
  tft->setTextSize(1);
  
  // Update ATtiny temperatures (left column)
  uint8_t y_left = 62; // Starting Y for first ATtiny temp
  for (uint8_t i = 0; i < 3; i++) {
    // Clear old temperature area
    tft->fillRect(60, y_left, 100, 10, COLOR_BG);
    
    // Draw new temperature
    drawTemperature(60, y_left, boards[board].temp_attiny[i], 
                   boards[board].temp_high_limit, boards[board].temp_low_limit);
    y_left += 12;
  }
  
  // Update MAX31865 temperatures (right column)
  uint8_t y_right = 62; // Starting Y for first PT100 temp
  for (uint8_t i = 0; i < 2; i++) {
    // Clear old temperature area
    tft->fillRect(210, y_right, 100, 10, COLOR_BG);
    
    // Draw new temperature
    if (boards[board].max_detected[i]) {
      drawTemperature(210, y_right, boards[board].temp_max[i], 
                     boards[board].temp_high_limit, boards[board].temp_low_limit);
    } else {
      tft->setCursor(210, y_right);
      tft->setTextColor(COLOR_ERROR);
      tft->print("N/A");
    }
    y_right += 12;
  }
  
  // Update PWM value
  tft->fillRect(35, 110, 50, 10, COLOR_BG);
  tft->setCursor(35, 110);
  tft->setTextColor(COLOR_TEXT);
  tft->print((uint16_t)boards[board].pwm_duty * 100 / 255);
  tft->print("%");
  
  // Update relay mode
  tft->fillRect(205, 110, 50, 10, COLOR_BG);
  tft->setCursor(205, 110);
  tft->setTextColor(COLOR_TEXT);
  tft->print(boards[board].relay_reversed ? "COOL" : "HEAT");
}

void DisplayManager::drawRunConfigScreen(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("Run Config");
  
  tft->setTextSize(1);
  uint8_t y = 30;
  uint8_t item = 0;
  
  // Config for each board
  for (uint8_t board = 0; board < num_boards; board++) {
    tft->setCursor(5, y);
    tft->setTextColor(COLOR_TEXT);
    tft->print("Board ");
    tft->print(board);
    tft->println(":");
    y += 12;
    
    char buf[32];
    
    // Enable
    sprintf(buf, "Enable: %s", boards[board].control_enabled ? "YES" : "NO");
    drawMenuItem(-1, y, buf, item == menu.selected_item && !menu.in_edit_mode,
                 item == menu.selected_item && menu.in_edit_mode);
    y += 12;
    item++;
    
    // Target temp
    sprintf(buf, "Target: %.1fC", boards[board].target_temp);
    drawMenuItem(-1, y, buf, item == menu.selected_item && !menu.in_edit_mode,
                 item == menu.selected_item && menu.in_edit_mode);
    y += 12;
    item++;
    
    // Sensor
    sprintf(buf, "Sensor: %s", boards[board].control_sensor == 0 ? "LOW" : "HIGH");
    drawMenuItem(-1, y, buf, item == menu.selected_item && !menu.in_edit_mode,
                 item == menu.selected_item && menu.in_edit_mode);
    y += 12;
    item++;
    
    // Mode (FIXED for entire run)
    sprintf(buf, "Mode:   %s", boards[board].control_mode == MODE_HEATING ? "HEAT" : "COOL");
    drawMenuItem(-1, y, buf, item == menu.selected_item && !menu.in_edit_mode,
                 item == menu.selected_item && menu.in_edit_mode);
    y += 15;
    item++;
  }
  
  // START button
  drawMenuItem(-1, y, ">>> START <<<", item == menu.selected_item, false);
  y += 12;
  item++;
  
  // BACK button
  drawMenuItem(-1, y, "Back", item == menu.selected_item, false);
}

void DisplayManager::drawRunActiveScreen(const MenuState& menu, const RunState& run_state, 
                                         const BoardConfig* boards, uint8_t num_boards) {
  clearScreen();
  drawHeader("Running");
  
  // Runtime
  unsigned long elapsed = (millis() - run_state.start_time) / 1000;
  tft->setTextSize(1);
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(5, 25);
  tft->print("Time: ");
  tft->print(elapsed / 60);
  tft->print("m ");
  tft->print(elapsed % 60);
  tft->println("s");
  
  // Show active boards
  uint8_t y = 45;
  uint8_t shown = 0;
  
  for (uint8_t board = 0; board < num_boards; board++) {
    if (!run_state.boards_running[board]) continue;
    
    // Highlight selected board
    if (shown == menu.selected_item) {
      tft->fillRect(0, y - 2, 320, 40, COLOR_SELECT);
    }
    
    tft->setCursor(5, y);
    tft->setTextColor(shown == menu.selected_item ? COLOR_BG : COLOR_TEXT);
    tft->print("B");
    tft->print(board);
    
    tft->setCursor(25, y);
    tft->print("Tgt:");
    tft->print(boards[board].target_temp, 1);
    
    tft->setCursor(100, y);
    tft->print("Cur:");
    float current = boards[board].temp_max[boards[board].control_sensor];
    
    // Color code current temp
    if (shown == menu.selected_item) {
      tft->setTextColor(COLOR_BG);
    } else if (fabs(current - boards[board].target_temp) < 1.0) {
      tft->setTextColor(COLOR_ACTIVE);
    } else if (fabs(current - boards[board].target_temp) < 5.0) {
      tft->setTextColor(COLOR_WARNING);
    } else {
      tft->setTextColor(COLOR_TEXT);
    }
    
    tft->print(current, 1);
    
    y += 12;
    
    tft->setCursor(25, y);
    tft->setTextColor(shown == menu.selected_item ? COLOR_BG : COLOR_TEXT);
    tft->print("PWM:");
    tft->print((uint16_t)boards[board].pwm_duty * 100 / 255);
    tft->print("%");
    
    tft->setCursor(100, y);
    tft->print(boards[board].relay_reversed ? "COOL" : "HEAT");
    
    y += 18;
    shown++;
  }
  
  // Stop button hint
  tft->setTextSize(1);
  tft->setTextColor(COLOR_ERROR);
  tft->setCursor(5, 160);
  tft->println("ENTER to STOP");
}

void DisplayManager::updateRunActiveData(const MenuState& menu, const RunState& run_state, 
                                         const BoardConfig* boards, uint8_t num_boards) {
  // Partial update - only redraw changing values
  
  // Update runtime
  tft->fillRect(40, 25, 100, 10, COLOR_BG);  // Wider clear to prevent leftover digits
  unsigned long elapsed = (millis() - run_state.start_time) / 1000;
  tft->setTextSize(1);
  tft->setTextColor(COLOR_TEXT);
  tft->setCursor(40, 25);
  tft->print(elapsed / 60);
  tft->print("m ");
  tft->print(elapsed % 60);
  tft->print("s");
  
  // Update board data
  uint8_t y = 45;
  uint8_t shown = 0;
  
  for (uint8_t board = 0; board < num_boards; board++) {
    if (!run_state.boards_running[board]) continue;
    
    bool is_selected = (shown == menu.selected_item);
    
    // Update current temperature - wider clear area
    tft->fillRect(130, y, 80, 10, is_selected ? COLOR_SELECT : COLOR_BG);
    tft->setCursor(130, y);
    float current = boards[board].temp_max[boards[board].control_sensor];
    
    if (is_selected) {
      tft->setTextColor(COLOR_BG);
    } else if (fabs(current - boards[board].target_temp) < 1.0) {
      tft->setTextColor(COLOR_ACTIVE);
    } else if (fabs(current - boards[board].target_temp) < 5.0) {
      tft->setTextColor(COLOR_WARNING);
    } else {
      tft->setTextColor(COLOR_TEXT);
    }
    tft->print(current, 1);
    
    // Update PWM
    y += 12;
    tft->fillRect(55, y, 60, 10, is_selected ? COLOR_SELECT : COLOR_BG);  // Wider clear
    tft->setCursor(55, y);
    tft->setTextColor(is_selected ? COLOR_BG : COLOR_TEXT);
    tft->print((uint16_t)boards[board].pwm_duty * 100 / 255);
    tft->print("%");
    
    y += 18;
    shown++;
  }
}

void DisplayManager::updateSettingsValue(uint8_t y, const char* label, float value, bool editing) {
  // Partial update for editing float values in settings screens
  // Only redraw the value part, not the entire menu
  
  // Clear the value area (after the label)
  tft->fillRect(100, y, 100, 10, COLOR_BG);
  
  // Redraw with updated value
  tft->setCursor(100, y);
  tft->setTextSize(1);
  
  if (editing) {
    tft->setTextColor(COLOR_ACTIVE);
  } else {
    tft->setTextColor(COLOR_TEXT);
  }
  
  tft->print(value, 1);
}

void DisplayManager::updateSettingsValue(uint8_t y, const char* label, const char* value, bool editing) {
  // Partial update for editing string values in settings screens
  
  // Clear the value area
  tft->fillRect(100, y, 100, 10, COLOR_BG);
  
  // Redraw with updated value
  tft->setCursor(100, y);
  tft->setTextSize(1);
  
  if (editing) {
    tft->setTextColor(COLOR_ACTIVE);
  } else {
    tft->setTextColor(COLOR_TEXT);
  }
  
  tft->print(value);
}
