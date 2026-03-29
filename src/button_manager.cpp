/*
 * Button Manager Implementation
 */

 #include "button_manager.h"

 ButtonManager::ButtonManager() : last_activity(0) {
   memset(&state, 0, sizeof(state));
 }
 
 void ButtonManager::begin() {
   // Configure button pins
   pinMode(BTN_LEFT, INPUT);   // Has internal pullup
   pinMode(BTN_RIGHT, INPUT);         // Input-only, external pullup
   pinMode(BTN_UP, INPUT);            // Input-only, external pullup
   pinMode(BTN_DOWN, INPUT);          // Input-only, external pullup
   pinMode(BTN_ENTER, INPUT);         // Input-only, external pullup
   
   last_activity = millis();
 }
 
 void ButtonManager::update() {
   // Read button states (active LOW)
   bool left_state = !digitalRead(BTN_LEFT);
   bool right_state = !digitalRead(BTN_RIGHT);
   bool up_state = !digitalRead(BTN_UP);
   bool down_state = !digitalRead(BTN_DOWN);
   bool enter_state = !digitalRead(BTN_ENTER);
   
   unsigned long now = millis();
   
   // LEFT button
   if (left_state && !state.left) {
     if (now - state.last_press[0] > DEBOUNCE_TIME) {
       Serial.println("Button pressed: LEFT");
       state.left_pressed = true;
       state.last_press[0] = now;
       state.repeat_time[0] = now + REPEAT_TIME;
       last_activity = now;
     }
   } else if (left_state && state.left) {
     if (now > state.repeat_time[0]) {
       Serial.println("Button pressed: LEFT_repeat");
       state.left_pressed = true;
       state.repeat_time[0] = now + REPEAT_RATE;
       last_activity = now;
     }
   } else {
     state.left_pressed = false;
   }
   state.left = left_state;
   
   // RIGHT button
   if (right_state && !state.right) {
     if (now - state.last_press[1] > DEBOUNCE_TIME) {
       Serial.println("Button pressed: RIGHT");
       state.right_pressed = true;
       state.last_press[1] = now;
       state.repeat_time[1] = now + REPEAT_TIME;
       last_activity = now;
     }
   } else if (right_state && state.right) {
     if (now > state.repeat_time[1]) {
       Serial.println("Button pressed: RIGHT_repeat");
       state.right_pressed = true;
       state.repeat_time[1] = now + REPEAT_RATE;
       last_activity = now;
     }
   } else {
     state.right_pressed = false;
   }
   state.right = right_state;
   
   // UP button
   if (up_state && !state.up) {
     if (now - state.last_press[2] > DEBOUNCE_TIME) {
       state.up_pressed = true;
       state.last_press[2] = now;
       state.repeat_time[2] = now + REPEAT_TIME;
       last_activity = now;
     }
   } else if (up_state && state.up) {
     if (now > state.repeat_time[2]) {
       state.up_pressed = true;
       state.repeat_time[2] = now + REPEAT_RATE;
       last_activity = now;
     }
   } else {
     state.up_pressed = false;
   }
   state.up = up_state;
   
   // DOWN button
   if (down_state && !state.down) {
     if (now - state.last_press[3] > DEBOUNCE_TIME) {
       Serial.println("Button pressed: DOWN");
       state.down_pressed = true;
       state.last_press[3] = now;
       state.repeat_time[3] = now + REPEAT_TIME;
       last_activity = now;
     }
   } else if (down_state && state.down) {
     if (now > state.repeat_time[3]) {
       Serial.println("Button pressed: DOWN_repeat");
       state.down_pressed = true;
       state.repeat_time[3] = now + REPEAT_RATE;
       last_activity = now;
     }
   } else {
     state.down_pressed = false;
   }
   state.down = down_state;
   
   // ENTER button (no repeat)
   if (enter_state && !state.enter) {
     if (now - state.last_press[4] > DEBOUNCE_TIME) {
       Serial.println("Button pressed: ENTER");
       state.enter_pressed = true;
       state.last_press[4] = now;
       state.repeat_time[4] = now + 4*REPEAT_TIME;
       last_activity = now;
       state.enter_repeat = false;
     }
   } else if (enter_state && state.enter) {
    if (now > state.repeat_time[4]) {
      Serial.println("Button pressed: ENTER_repeat");
      state.repeat_time[4] = now + REPEAT_RATE;
      last_activity = now;
      //reset display
      state.enter_pressed = false;
      state.enter_repeat = true;


      
    }
   }
   state.enter = enter_state;
 }
 
 // One-shot button press functions - consume flag after reading
 bool ButtonManager::isLeftPressed() {
   if (state.left_pressed) {
     state.left_pressed = false;
     return true;
   }
   return false;
 }
 
 bool ButtonManager::isRightPressed() {
   if (state.right_pressed) {
     state.right_pressed = false;
     return true;
   }
   return false;
 }
 
 bool ButtonManager::isUpPressed() {
   if (state.up_pressed) {
     state.up_pressed = false;
     return true;
   }
   return false;
 }
 
 bool ButtonManager::isDownPressed() {
   if (state.down_pressed) {
     state.down_pressed = false;
     return true;
   }
   return false;
 }
 
 bool ButtonManager::isEnterPressed() {
   if (state.enter_pressed) {
     state.enter_pressed = false;
     return true;
   }
   return false;
 }
 bool ButtonManager::isEnterPressedRepeat() {
  if (state.enter_repeat) {
    state.enter_repeat = false;
    return true;
  }
  return false;
}