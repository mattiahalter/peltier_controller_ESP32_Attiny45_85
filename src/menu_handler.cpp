/*
 * Menu Handler Implementation
 */

#include "menu_handler.h"

MenuHandler::MenuHandler(ButtonManager* buttons, SettingsManager* settings, ControlManager* control)
  : buttons(buttons), settings(settings), control(control), hardware(nullptr) {
  memset(&menu, 0, sizeof(menu));
}

void MenuHandler::begin() {
  menu.current_screen = MENU_MAIN;
  menu.selected_item = 0;
  menu.selected_board = 0;
  menu.in_edit_mode = false;
  menu.status_show_roms = false;  // Start with temperature view
  menu.editing_cs_high = false;   // Start with LOW side
  menu.last_activity = millis();
}

void MenuHandler::saveSettingsToFile(BoardConfig* boards, uint8_t num_boards) {
  SystemSettings sys_settings;
  sys_settings.num_boards = num_boards;
  
  for (uint8_t i = 0; i < num_boards; i++) {
    sys_settings.boards[i].address = boards[i].address;
    sys_settings.boards[i].cs_pin_low = boards[i].cs_pins[0];
    sys_settings.boards[i].cs_pin_high = boards[i].cs_pins[1];
    sys_settings.boards[i].temp_high_limit = boards[i].temp_high_limit;
    sys_settings.boards[i].temp_low_limit = boards[i].temp_low_limit;
    sys_settings.boards[i].delta_limit = boards[i].delta_limit;
    sys_settings.boards[i].pid_kp = boards[i].pid_kp;
    sys_settings.boards[i].pid_ki = boards[i].pid_ki;
    sys_settings.boards[i].pid_kd = boards[i].pid_kd;
  }
  
  settings->saveSettings(sys_settings);
}

void MenuHandler::handleInput(MenuState& menu_state, BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  // Update menu state reference
  menu = menu_state;
  
  // Check if any button pressed (without consuming flags)
  if (!buttons->anyButtonPressed()) {
    menu_state = menu;
    return;
  }
  
  // Handle based on current screen
  switch (menu.current_screen) {
    case MENU_MAIN:
      handleMainMenu();
      break;
    case MENU_SETTINGS:
      handleSettingsMenu();
      break;
    case MENU_SETTINGS_BOARD:
      handleSettingsBoardMenu(boards, num_boards);
      break;
    case MENU_SETTINGS_MAX:
      handleSettingsMaxMenu(boards, num_boards);
      break;
    case MENU_SETTINGS_PID:
      handleSettingsPIDMenu(boards, num_boards);
      break;
    case MENU_SETTINGS_CS_PINS:
      handleSettingsCSPinMenu(boards, num_boards);
      break;
    case MENU_SETTINGS_MANUAL:
      handleSettingsManualMenu(boards, num_boards, run_state);
      break;
    case MENU_STATUS:
      handleStatusMenu(num_boards);
      break;
    case MENU_RUN_CONFIG:
      handleRunConfigMenu(boards, num_boards, run_state);
      break;
    case MENU_RUN_ACTIVE:
      handleRunActiveMenu(boards, num_boards, run_state);
      break;
  }
  
  // Update menu state
  menu_state = menu;
}
void MenuHandler::circular_up_down_menu(u_int8_t num_menu_elements)
{
  if (buttons->isUpPressed()) {
    if(menu.selected_item > 0)
    {
      menu.selected_item--;
    }
    else if (menu.selected_item == 0) {
      menu.selected_item=num_menu_elements;
    }
  }
  if (buttons->isDownPressed()) {
    if(menu.selected_item < num_menu_elements)
    {
      menu.selected_item++;
    }
    else if (menu.selected_item == num_menu_elements) {
      menu.selected_item =0;
    }
  }
}
void MenuHandler::handleMainMenu() {
  circular_up_down_menu(3);
  
  if (buttons->isEnterPressed()) {
    switch (menu.selected_item) {
      case 0:  // Settings
        menu.current_screen = MENU_SETTINGS;
        menu.selected_item = 0;
        break;
      case 1:  // Status
        menu.current_screen = MENU_STATUS;
        menu.selected_item = 0;
        break;
      case 2:  // Run
        menu.current_screen = MENU_RUN_CONFIG;
        menu.selected_item = 0;
        break;
    }
  }
}

void MenuHandler::handleSettingsMenu() {
  circular_up_down_menu(5);

  if (buttons->isEnterPressed()) {
    switch (menu.selected_item) {
      case 0:  // Board addresses
        menu.current_screen = MENU_SETTINGS_BOARD;
        menu.selected_item = 0;
        menu.selected_board = 0;
        break;
      case 1:  // CS Pin Assignment
        menu.current_screen = MENU_SETTINGS_CS_PINS;
        menu.selected_item = 0;
        menu.selected_board = 0;
        menu.editing_cs_high = false;
        break;
      case 2:  // MAX31865 limits
        menu.current_screen = MENU_SETTINGS_MAX;
        menu.selected_item = 0;
        menu.selected_board = 0;
        break;
      case 3:  // PID settings
        menu.current_screen = MENU_SETTINGS_PID;
        menu.selected_item = 0;
        menu.selected_board = 0;
        break;
      case 4:  // Manual Mode
        menu.current_screen = MENU_SETTINGS_MANUAL;
        menu.selected_item = 0;
        menu.selected_board = 0;
        break;
      case 5:  // Back
        menu.current_screen = MENU_MAIN;
        menu.selected_item = 0;
        break;
    }
  }
  if (buttons->isLeftPressed()) {
    menu.current_screen = MENU_MAIN;
    menu.selected_item = 0;
  }
}

void MenuHandler::handleSettingsManualMenu(BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  uint8_t num_param = 3;
  uint8_t param = menu.selected_item % num_param;  // 0=pwm, 1=polarity, 2=toggle on(pwm)/off(pwm=0)
  uint8_t board = menu.selected_item / num_param; //rounds since integer

  if (!menu.in_edit_mode) {
    circular_up_down_menu(num_boards * num_param +2);
    if (buttons->isEnterPressed()) {
      if (menu.selected_item < num_boards * num_param) {

        switch (param) {
          case 0: menu.in_edit_mode = true; menu.selected_board = board;break;
          case 1: menu.in_edit_mode = true; menu.selected_board = board;break;
          case 2: 
          
            menu.in_edit_mode = false;
            //toggle (send settings to attiny)
            boards[menu.selected_board].manual_on = !boards[menu.selected_board].manual_on;
            
            if(boards[menu.selected_board].manual_on) //toggle ON
            {
              // Set relay to configured mode 
              hardware->setRelay(boards[menu.selected_board].address, boards[menu.selected_board].manual_polarity);
              
              // Start with 0 PWM
              hardware->setPWM(boards[menu.selected_board].address, boards[menu.selected_board].manual_pwm);
              
              Serial.print("Board ");
              Serial.print(menu.selected_board);
              Serial.print(" started in MANUAL MODE  ");
              Serial.print(boards[menu.selected_board].manual_polarity == MODE_HEATING ? "HEATING" : "COOLING");
              Serial.print(" mode, pwm: ");
              Serial.println(boards[menu.selected_board].manual_pwm);
            }
            else{ //toggle OFF
                            
              // Start with 0 PWM
              hardware->setPWM(boards[menu.selected_board].address, 0);
              
              Serial.print("Board ");
              Serial.print(menu.selected_board);
              Serial.print(" stopped MANUAL MODE  ");
              Serial.print(boards[menu.selected_board].manual_polarity == MODE_HEATING ? "HEATING" : "COOLING");
              Serial.print(" mode, pwm: ");
              Serial.println(0);
            }
            break;

          
        }
        
      } else {
        switch (param) {
          case 0: menu.in_edit_mode = true;break;
          case 1: 
                  //toggle (send settings to attiny)
                  menu.fan_on=!menu.fan_on;
                    
                  if(menu.fan_on) //toggle fan ON
                  {
                    // Set fan PWM 
                    hardware->setFanSpeed(menu.fan_pwm);
                    

                    Serial.print("started Fan in MANUAL MODE. pwm: ");
                    Serial.println(menu.fan_pwm);
                  }
                  else{ //toggle OFF
                                  
                    // Start with 0 PWM
                    hardware->setFanSpeed(0);

                    
                    Serial.println("stopped Fan in MANUAL MODE. pwm: 0");
                  }
                  break;
          case 2: 
                // Back
                menu.current_screen = MENU_SETTINGS;
                menu.selected_item = 4;
                //toggle all manual controls off
                for (uint8_t i = 0; i < num_boards; i++) {
                  boards[i].manual_on = false;
                }
                break;
                control->stopRun(boards, num_boards, run_state);
        }
        
      }
    }
    if (buttons->isLeftPressed()) {
      menu.current_screen = MENU_SETTINGS;
      menu.selected_item = 4;
      //toggle all manual controls off
      for (uint8_t i = 0; i < num_boards; i++) {
        boards[i].manual_on = false;
      }
      control->stopRun(boards, num_boards, run_state);


    }
  } else {
    // Editing limits


    float step = 1.0;
    if (buttons->isRightHeld()) step = 5.0;
    
    if (buttons->isUpPressed()) {
      if (menu.selected_item < num_boards * num_param) {
        switch (param) {
          case 0: boards[menu.selected_board].manual_pwm += step; 
          if(boards[menu.selected_board].manual_on){
              hardware->setRelay(boards[menu.selected_board].address, boards[menu.selected_board].manual_polarity);
              hardware->setPWM(boards[menu.selected_board].address, boards[menu.selected_board].manual_pwm);
            }
            break;
          case 1: boards[menu.selected_board].manual_polarity = true; break;
          case 2: 
            /*error: something is wrong, set all outputs to 0*/
            manual_emergency_stop(boards,  num_boards, run_state); 
            break;
          
        }
      }
      else{
        if(param==0)//fan PWM
        {
          menu.fan_pwm+= step;
          if(menu.fan_on) //toggle fan ON
          {
            // Set fan PWM 
            hardware->setFanSpeed(menu.fan_pwm);
        }
      }
      }
    }
    if (buttons->isDownPressed()) {
      if (menu.selected_item < num_boards * num_param) {
        switch (param) {
          case 0: boards[menu.selected_board].manual_pwm -= step; 
          if(boards[menu.selected_board].manual_on){
            hardware->setRelay(boards[menu.selected_board].address, boards[menu.selected_board].manual_polarity);
            hardware->setPWM(boards[menu.selected_board].address, boards[menu.selected_board].manual_pwm);
          }
          break;
          case 1: boards[menu.selected_board].manual_polarity = false; break;
          case 2: 
            /*error: something is wrong, set all outputs to 0*/
            manual_emergency_stop(boards,  num_boards, run_state); 
            break;
          
        }
      }
      else{
        if(param==0)//fan PWM
        {
          menu.fan_pwm-= step;
          if(menu.fan_on) //toggle fan ON
          {
            // Set fan PWM 
            hardware->setFanSpeed(menu.fan_pwm);
        }
        }
      }
    }
    if (buttons->isEnterPressed()) {
      menu.in_edit_mode = false;
      saveSettingsToFile(boards, num_boards);
    }
    if (buttons->isLeftPressed()) {
      menu.in_edit_mode = false;
    }
  }
}
void MenuHandler::manual_emergency_stop(BoardConfig* boards, uint8_t num_boards, RunState& run_state)
{
  control->emergencyStop(boards, num_boards, run_state);
  for (uint8_t i = 0; i < num_boards; i++) {
    boards[i].manual_on = false;
  }

}
void MenuHandler::handleSettingsBoardMenu(BoardConfig* boards, uint8_t num_boards) {
  if (!menu.in_edit_mode) {
    circular_up_down_menu(num_boards);

    if (buttons->isEnterPressed()) {
      if (menu.selected_item < num_boards) {
        menu.in_edit_mode = true;
        menu.selected_board = menu.selected_item;
      } else {
        // Back
        menu.current_screen = MENU_SETTINGS;
        menu.selected_item = 0;
      }
    }
    if (buttons->isLeftPressed()) {
      menu.current_screen = MENU_SETTINGS;
      menu.selected_item = 0;
    }
  } else {
    // Editing board address
    if (buttons->isUpPressed()) {
      uint8_t new_addr = boards[menu.selected_board].address + 1;
      if (new_addr <= 0x7F) {
        boards[menu.selected_board].address = new_addr;
      }
    }
    if (buttons->isDownPressed()) {
      uint8_t new_addr = boards[menu.selected_board].address - 1;
      if (new_addr >= 0x08) {
        boards[menu.selected_board].address = new_addr;
      }
    }
    if (buttons->isEnterPressed()) {
      menu.in_edit_mode = false;
      saveSettingsToFile(boards, num_boards);
    }
    if (buttons->isLeftPressed()) {
      menu.in_edit_mode = false;
    }
  }
}

void MenuHandler::handleSettingsMaxMenu(BoardConfig* boards, uint8_t num_boards) {
  if (!menu.in_edit_mode) {
    circular_up_down_menu(num_boards * 3);

    if (buttons->isEnterPressed()) {
      if (menu.selected_item < num_boards * 3) {
        menu.in_edit_mode = true;
        menu.selected_board = menu.selected_item / 3;
      } else {
        // Back
        menu.current_screen = MENU_SETTINGS;
        menu.selected_item = 1;
      }
    }
    if (buttons->isLeftPressed()) {
      menu.current_screen = MENU_SETTINGS;
      menu.selected_item = 1;
    }
  } else {
    // Editing limits
    uint8_t param = menu.selected_item % 3;  // 0=high, 1=low, 2=delta
    float step = 1.0;
    if (buttons->isRightHeld()) step = 5.0;
    
    if (buttons->isUpPressed()) {
      switch (param) {
        case 0: boards[menu.selected_board].temp_high_limit += step; break;
        case 1: boards[menu.selected_board].temp_low_limit += step; break;
        case 2: boards[menu.selected_board].delta_limit += step; break;
      }
    }
    if (buttons->isDownPressed()) {
      switch (param) {
        case 0: boards[menu.selected_board].temp_high_limit -= step; break;
        case 1: boards[menu.selected_board].temp_low_limit -= step; break;
        case 2: boards[menu.selected_board].delta_limit -= step; break;
      }
    }
    if (buttons->isEnterPressed()) {
      menu.in_edit_mode = false;
      saveSettingsToFile(boards, num_boards);
    }
    if (buttons->isLeftPressed()) {
      menu.in_edit_mode = false;
    }
  }
}

void MenuHandler::handleSettingsPIDMenu(BoardConfig* boards, uint8_t num_boards) {
  if (!menu.in_edit_mode) {
    circular_up_down_menu(num_boards * 3);

    if (buttons->isEnterPressed()) {
      if (menu.selected_item < num_boards * 3) {
        menu.in_edit_mode = true;
        menu.selected_board = menu.selected_item / 3;
      } else {
        // Back
        menu.current_screen = MENU_SETTINGS;
        menu.selected_item = 2;
      }
    }
    if (buttons->isLeftPressed()) {
      menu.current_screen = MENU_SETTINGS;
      menu.selected_item = 2;
    }
  } else {
    // Editing PID values
    uint8_t param = menu.selected_item % 3;  // 0=Kp, 1=Ki, 2=Kd
    float step = 0.1;
    if (buttons->isRightHeld()) step = 1.0;
    
    if (buttons->isUpPressed()) {
      switch (param) {
        case 0: boards[menu.selected_board].pid_kp += step; break;
        case 1: boards[menu.selected_board].pid_ki += step; break;
        case 2: boards[menu.selected_board].pid_kd += step; break;
      }
    }
    if (buttons->isDownPressed()) {
      switch (param) {
        case 0: 
          boards[menu.selected_board].pid_kp -= step;
          if (boards[menu.selected_board].pid_kp < 0) 
            boards[menu.selected_board].pid_kp = 0;
          break;
        case 1: 
          boards[menu.selected_board].pid_ki -= step;
          if (boards[menu.selected_board].pid_ki < 0) 
            boards[menu.selected_board].pid_ki = 0;
          break;
        case 2: 
          boards[menu.selected_board].pid_kd -= step;
          if (boards[menu.selected_board].pid_kd < 0) 
            boards[menu.selected_board].pid_kd = 0;
          break;
      }
    }
    if (buttons->isEnterPressed()) {
      menu.in_edit_mode = false;
      saveSettingsToFile(boards, num_boards);
    }
    if (buttons->isLeftPressed()) {
      menu.in_edit_mode = false;
    }
  }
}

void MenuHandler::handleSettingsCSPinMenu(BoardConfig* boards, uint8_t num_boards) {
  if (!hardware) {
    Serial.println("ERROR: Hardware manager not set!");
    menu.current_screen = MENU_SETTINGS;
    menu.selected_item = 1;
    return;
  }
  
  if (!menu.in_edit_mode) {
    // Navigation mode
    circular_up_down_menu(num_boards * 3);

    
    if (buttons->isEnterPressed()) {
      if (menu.selected_item < num_boards * 2) {
        // Enter edit mode
        menu.in_edit_mode = true;
        menu.selected_board = menu.selected_item / 2;
        menu.editing_cs_high = (menu.selected_item % 2) == 1;  // 0=LOW, 1=HIGH
      } else {
        // Back button
        menu.current_screen = MENU_SETTINGS;
        menu.selected_item = 1;
      }
    }
    
    if (buttons->isLeftPressed()) {
      menu.current_screen = MENU_SETTINGS;
      menu.selected_item = 1;
    }
    
  } else {
    // Editing mode - cycle through detected CS pins
    int8_t detected_cs[NUM_AVAILABLE_CS_PINS];
    uint8_t num_detected = hardware->getDetectedCSPins(detected_cs, NUM_AVAILABLE_CS_PINS);
    
    // Get current CS pin value
    int8_t* current_cs = menu.editing_cs_high ? 
                         &boards[menu.selected_board].cs_pins[1] : 
                         &boards[menu.selected_board].cs_pins[0];
    int8_t other_cs = menu.editing_cs_high ? 
                      boards[menu.selected_board].cs_pins[0] : 
                      boards[menu.selected_board].cs_pins[1];
    
    // Find current position in detected list (-1 means unassigned)
    int8_t current_idx = -1;
    for (uint8_t i = 0; i < num_detected; i++) {
      if (detected_cs[i] == *current_cs) {
        current_idx = i;
        break;
      }
    }
    
    if (buttons->isUpPressed()) {
      // Cycle forward through options
      do {
        current_idx++;
        if (current_idx >= (int8_t)num_detected) {
          *current_cs = -1;  // Unassigned
          break;
        } else {
          *current_cs = detected_cs[current_idx];
        }
      } while (*current_cs == other_cs);  // Skip if same as other side
    }
    
    if (buttons->isDownPressed()) {
      // Cycle backward through options
      do {
        current_idx--;
        if (current_idx < 0) {
          *current_cs = -1;  // Unassigned
          break;
        } else {
          *current_cs = detected_cs[current_idx];
        }
      } while (*current_cs == other_cs);  // Skip if same as other side
    }
    
    if (buttons->isEnterPressed()) {
      // Save and exit edit mode
      menu.in_edit_mode = false;
      saveSettingsToFile(boards, num_boards);
      
      // Show warning that sensor detection needs to be re-run
      Serial.println("WARNING: CS pins changed! Restart ESP32 to re-detect sensors.");
    }
    
    if (buttons->isLeftPressed()) {
      // Cancel edit
      menu.in_edit_mode = false;
    }
  }
}

void MenuHandler::handleStatusMenu(uint8_t num_boards) {
  if (buttons->isLeftPressed()) {
    if (menu.status_show_roms) {
      // Currently showing ROMs, switch back to temps
      menu.status_show_roms = false;
    } else {
      // Currently showing temps, go back to main menu
      menu.current_screen = MENU_MAIN;
      menu.selected_item = 1;
    }
  }
  if (buttons->isRightPressed()) {
    // Switch to ROM view
    menu.status_show_roms = true;
  }
  if (buttons->isEnterPressed()) {
    menu.current_screen = MENU_MAIN;
    menu.selected_item = 1;
  }
  if (buttons->isUpPressed() && menu.selected_item > 0) {
    menu.selected_item--;
  }
  if (buttons->isDownPressed() && menu.selected_item < num_boards - 1) {
    menu.selected_item++;
  }
}

void MenuHandler::handleRunConfigMenu(BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  if (!menu.in_edit_mode) {
    // Calculate total items: boards * 4 params + 1 start button + 1 back
    uint8_t total_items = num_boards * 4 + 2;
    
    circular_up_down_menu(total_items-1);

    
    if (buttons->isEnterPressed()) {
      if (menu.selected_item == total_items - 2) {
        // START button
        if (control->startRun(boards, num_boards, run_state)) {
          menu.current_screen = MENU_RUN_ACTIVE;
          menu.selected_item = 0;
        }
      } else if (menu.selected_item == total_items - 1) {
        // BACK button
        menu.current_screen = MENU_MAIN;
        menu.selected_item = 2;
      } else {
        // Editing a parameter
        menu.in_edit_mode = true;
        menu.selected_board = menu.selected_item / 4;
      }
    }
    
    if (buttons->isLeftPressed()) {
      menu.current_screen = MENU_MAIN;
      menu.selected_item = 2;
    }
  } else {
    // Editing run config
    uint8_t param = menu.selected_item % 4;  // 0=enable, 1=target, 2=sensor, 3=mode
    float step = 0.5;
    if (buttons->isRightHeld()) step = 5.0;
    
    if (buttons->isUpPressed()) {
      switch (param) {
        case 0:  // Enable
          boards[menu.selected_board].control_enabled = true;
          break;
        case 1:  // Target temp
          boards[menu.selected_board].target_temp += step;
          break;
        case 2:  // Control sensor
          boards[menu.selected_board].control_sensor = 
            (boards[menu.selected_board].control_sensor + 1) % 2;
          break;
        case 3:  // Control mode
          boards[menu.selected_board].control_mode = 
            (boards[menu.selected_board].control_mode == MODE_HEATING) ? MODE_COOLING : MODE_HEATING;
          // Auto-select sensor: HIGH for heating, LOW for cooling
          boards[menu.selected_board].control_sensor = 
            (boards[menu.selected_board].control_mode == MODE_HEATING) ? 1 : 0;
          break;
      }
    }
    
    if (buttons->isDownPressed()) {
      switch (param) {
        case 0:  // Enable
          boards[menu.selected_board].control_enabled = false;
          break;
        case 1:  // Target temp
          boards[menu.selected_board].target_temp -= step;
          break;
        case 2:  // Control sensor
          boards[menu.selected_board].control_sensor = 
            (boards[menu.selected_board].control_sensor + 1) % 2;
          break;
        case 3:  // Control mode
          boards[menu.selected_board].control_mode = 
            (boards[menu.selected_board].control_mode == MODE_HEATING) ? MODE_COOLING : MODE_HEATING;
          // Auto-select sensor: HIGH for heating, LOW for cooling
          boards[menu.selected_board].control_sensor = 
            (boards[menu.selected_board].control_mode == MODE_HEATING) ? 1 : 0;
          break;
      }
    }
    
    if (buttons->isEnterPressed() || buttons->isLeftPressed()) {
      menu.in_edit_mode = false;
    }
  }
}

void MenuHandler::handleRunActiveMenu(BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  if (buttons->isEnterPressed()) {
    // Emergency stop
    control->stopRun(boards, num_boards, run_state);
    menu.current_screen = MENU_MAIN;
    menu.selected_item = 0;
  }
  if (buttons->isUpPressed() && menu.selected_item > 0) {
    menu.selected_item--;
  }
  // Count running boards for max selection
  uint8_t running_count = 0;
  for (uint8_t i = 0; i < num_boards; i++) {
    if (run_state.boards_running[i]) running_count++;
  }
  if (buttons->isDownPressed() && menu.selected_item < running_count - 1) {
    menu.selected_item++;
  }
}
