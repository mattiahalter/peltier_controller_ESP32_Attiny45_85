/*
 * Display Manager
 * Handles all TFT display and menu rendering
 */

#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include "data_structures.h"
#include "config.h"

class DisplayManager {
public:

  DisplayManager(Adafruit_ST7789* tft);
  
  // Initialize display
  void begin();
  
  // Draw screens
  void drawMainMenu(const MenuState& menu);
  void drawSettingsMenu(const MenuState& menu);
  void drawSettingsBoardMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards);
  void drawSettingsManualMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards);
  void drawSettingsMaxMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards);
  void drawSettingsPIDMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards);
  void drawSettingsCSPinMenu(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards);
  void drawStatusScreen(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards);
  void drawStatusROMScreen(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards);
  void drawRunConfigScreen(const MenuState& menu, const BoardConfig* boards, uint8_t num_boards);
  void drawRunActiveScreen(const MenuState& menu, const RunState& run_state, const BoardConfig* boards, uint8_t num_boards);
  
  // Partial update functions (update only dynamic data without flicker)
  void updateStatusTemperatures(const MenuState& menu, const BoardConfig* boards);
  void updateRunActiveData(const MenuState& menu, const RunState& run_state, const BoardConfig* boards, uint8_t num_boards);
  void updateSettingsValue(uint8_t y, const char* label, float value, bool editing);
  void updateSettingsValue(uint8_t y, const char* label, const char* value, bool editing);
  
  // Helper functions
  void showMessage(const char* title, const char* message);
  void showError(const char* error);
  void clearScreen();
  void reset();

  bool startDraw() {
    if (drawing) {
      Serial.println("WARNING: Display busy, skipping draw");
      return false;
    }
    drawing = true;
    return true;
  }
  
  void endDraw() {
    drawing = false;
  }

private:
  Adafruit_ST7789* tft;
  bool drawing = false;

  
  // Helper drawing functions
  void drawHeader(const char* title);
  void drawMenuItem(int8_t x,uint8_t y, const char* text, bool selected, bool editing);
  void drawTemperature(uint8_t x, uint8_t y, float temp, float limit_high, float limit_low);
};

#endif // DISPLAY_MANAGER_H
