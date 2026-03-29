/*
 * Menu Handler
 * Handles menu navigation and input processing
 */

#ifndef MENU_HANDLER_H
#define MENU_HANDLER_H

#include "data_structures.h"
#include "button_manager.h"
#include "settings_manager.h"
#include "control_manager.h"

class MenuHandler {
public:
  MenuHandler(ButtonManager* buttons, SettingsManager* settings, ControlManager* control);
  
  // Initialize menu
  void begin();
  
  // Set hardware manager reference (needed for CS pin detection)
  void setHardwareManager(HardwareManager* hw) { hardware = hw; }
  
  // Process button input and update menu state
  void handleInput(MenuState& menu, BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  
  // Get current menu state
  MenuState& getMenuState() { return menu; }

private:
  ButtonManager* buttons;
  SettingsManager* settings;
  ControlManager* control;
  HardwareManager* hardware;
  MenuState menu;
  
  // Individual screen handlers
  void handleMainMenu();
  void handleSettingsMenu();
  void handleSettingsBoardMenu(BoardConfig* boards, uint8_t num_boards);
  void handleSettingsMaxMenu(BoardConfig* boards, uint8_t num_boards);
  void handleSettingsPIDMenu(BoardConfig* boards, uint8_t num_boards);
  void handleSettingsCSPinMenu(BoardConfig* boards, uint8_t num_boards);
  void handleSettingsManualMenu(BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  void handleStatusMenu(uint8_t num_boards);
  void handleRunConfigMenu(BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  void handleRunActiveMenu(BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  
  // Helper to save board settings to JSON
  void saveSettingsToFile(BoardConfig* boards, uint8_t num_boards);
  void manual_emergency_stop(BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  void circular_up_down_menu(u_int8_t num_menu_elements);

};

#endif // MENU_HANDLER_H
