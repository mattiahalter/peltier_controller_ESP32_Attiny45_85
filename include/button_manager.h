/*
 * Button Manager
 * Handles button input, debouncing, and menu navigation
 */

#ifndef BUTTON_MANAGER_H
#define BUTTON_MANAGER_H

#include "data_structures.h"
#include "config.h"

class ButtonManager {
public:
  ButtonManager();
  
  // Initialize button pins
  void begin();
  
  // Update button states (call every loop)
  void update();
  
  // Get button states (one-shot - clears flag after reading)
  bool isLeftPressed();
  bool isRightPressed();
  bool isUpPressed();
  bool isDownPressed();
  bool isEnterPressed();
  bool isEnterPressedRepeat();
  
  // Check if any button is pressed (without consuming flags)
  bool anyButtonPressed() const { 
    return state.left_pressed || state.right_pressed || 
           state.up_pressed || state.down_pressed || state.enter_pressed; 
  }
  
  // Check if right button is held (for fast adjust)
  bool isRightHeld() const { return state.right; }
  
  // Reset activity timer
  void resetActivity() { last_activity = millis(); }
  
  // Get time since last activity
  unsigned long getInactivityTime() const { return millis() - last_activity; }

private:
  ButtonState state;
  unsigned long last_activity;
};

#endif // BUTTON_MANAGER_H
