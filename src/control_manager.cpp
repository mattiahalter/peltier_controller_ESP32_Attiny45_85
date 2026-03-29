/*
 * Control Manager Implementation
 * PID control with FIXED polarity during run (no mode switching)
 */

#include "control_manager.h"

ControlManager::ControlManager(HardwareManager* hardware) : hardware(hardware), emergencyFanMode(false) {}

bool ControlManager::startRun(BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  Serial.println("\n=== Starting Run ===");
  
  run_state.active = true;
  run_state.start_time = millis();
  
  bool any_enabled = false;
  
  for (uint8_t i = 0; i < num_boards; i++) {
    if (boards[i].control_enabled) {
      // CRITICAL: Check that BOTH sensors are detected AND CS pins assigned
      bool has_both_sensors = boards[i].max_detected[0] && boards[i].max_detected[1];
      bool has_both_cs_pins = (boards[i].cs_pins[0] >= 0) && (boards[i].cs_pins[1] >= 0);
      
      if (!has_both_sensors || !has_both_cs_pins) {
        Serial.print("ERROR: Board ");
        Serial.print(i);
        Serial.print(" cannot start - ");
        if (!has_both_cs_pins) {
          Serial.println("CS pins not assigned!");
        } else {
          Serial.println("sensors not detected!");
        }
        boards[i].control_enabled = false;
        run_state.boards_running[i] = false;
        continue;
      }
      
      run_state.boards_running[i] = true;
      any_enabled = true;
      
      // Reset PID state
      boards[i].pid_integral = 0;
      boards[i].pid_last_error = 0;
      boards[i].pid_last_time = 0;
      
      // Set relay to configured mode (FIXED for entire run)
      boards[i].relay_reversed = (boards[i].control_mode == MODE_COOLING);
      hardware->setRelay(boards[i].address, boards[i].relay_reversed);
      
      // Start with 0 PWM
      boards[i].pwm_duty = 0;
      hardware->setPWM(boards[i].address, 0);
      
      Serial.print("Board ");
      Serial.print(i);
      Serial.print(" started in ");
      Serial.print(boards[i].control_mode == MODE_HEATING ? "HEATING" : "COOLING");
      Serial.print(" mode, target: ");
      Serial.print(boards[i].target_temp);
      Serial.println("°C");
    } else {
      run_state.boards_running[i] = false;
    }
  }
  
  if (!any_enabled) {
    Serial.println("ERROR: No boards enabled for run!");
    run_state.active = false;
    return false;
  }
  
  Serial.println("Run started successfully");
  return true;
}

void ControlManager::stopRun(BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  Serial.println("\n=== Stopping Run ===");
  
  // Stop all boards
  for (uint8_t i = 0; i < num_boards; i++) {
    hardware->setPWM(boards[i].address, 0);
    boards[i].pwm_duty = 0;
    run_state.boards_running[i] = false;
  }
  
  run_state.active = false;
  
  Serial.println("Run stopped");
}

void ControlManager::emergencyStop(BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  Serial.println("\n!!! EMERGENCY STOP !!!");
  
  // Immediately shut down all boards
  for (uint8_t i = 0; i < num_boards; i++) {
    hardware->setPWM(boards[i].address, 0);
    boards[i].pwm_duty = 0;
    run_state.boards_running[i] = false;
  }
  
  run_state.active = false;
}

void ControlManager::calculatePID(BoardConfig& board, unsigned long now) {
  // Get current temperature from selected sensor
  float current_temp = board.temp_max[board.control_sensor];
  float target = board.target_temp;
  
  // Calculate error based on mode
  // In HEATING mode: positive error means we need more heat (current < target)
  // In COOLING mode: positive error means we need more cooling (current > target)
  float error;
  if (board.control_mode == MODE_HEATING) {
    error = target - current_temp;  // Positive = need heating
  } else {
    error = current_temp - target;  // Positive = need cooling
  }
  
  // Calculate time delta
  float dt = 0.5;  // Default 500ms
  if (board.pid_last_time > 0) {
    dt = (now - board.pid_last_time) / 1000.0;
  }
  board.pid_last_time = now;
  
  // PID calculation
  float P = board.pid_kp * error;
  
  // Integral with anti-windup
  board.pid_integral += error * dt;
  if (board.pid_integral > 100) board.pid_integral = 100;
  if (board.pid_integral < -100) board.pid_integral = -100;
  float I = board.pid_ki * board.pid_integral;
  
  // Derivative
  float derivative = (error - board.pid_last_error) / dt;
  float D = board.pid_kd * derivative;
  board.pid_last_error = error;
  
  float output = P + I + D;
  
  // Determine PWM (always positive, mode is already set in relay)
  uint8_t pwm_percent = 0;
  
  // Deadband of 0.5Ã‚Â°C
  if (fabs(target - current_temp) > 0.5) {
    // Output should be positive if we need to apply power
    if (output > 0) {
      pwm_percent = constrain(output, 0, 100);
    } else {
      // If output is negative, we're overshooting but can't reverse
      // Just turn off PWM
      pwm_percent = 0;
    }
  }
  
  // Set PWM (relay polarity was set at run start and doesn't change)
  uint8_t duty = (uint16_t)pwm_percent * 255 / 100;
  board.pwm_duty = duty;
  hardware->setPWM(board.address, duty);
}

void ControlManager::updatePID(BoardConfig* boards, uint8_t num_boards, const RunState& run_state) {
  if (!run_state.active) return;
  
  unsigned long now = millis();
  
  for (uint8_t i = 0; i < num_boards; i++) {
    if (!run_state.boards_running[i]) continue;
    
    calculatePID(boards[i], now);
    
    // Debug output for first board only
    if (i == 0) {
      float current = boards[i].temp_max[boards[i].control_sensor];
      float error = (boards[i].control_mode == MODE_HEATING) ? 
                    (boards[i].target_temp - current) : 
                    (current - boards[i].target_temp);
      
      Serial.print("PID B0: Tgt=");
      Serial.print(boards[i].target_temp, 1);
      Serial.print(" Cur=");
      Serial.print(current, 1);
      Serial.print(" Err=");
      Serial.print(error, 2);
      Serial.print(" PWM=");
      Serial.print((uint16_t)boards[i].pwm_duty * 100 / 255);
      Serial.print("% Mode=");
      Serial.println(boards[i].control_mode == MODE_HEATING ? "HEAT" : "COOL");
    }
  }
}

bool ControlManager::checkBoardSafety(BoardConfig& board, uint8_t board_idx) {
  bool violation = false;
  String reason = "";
  
  // Check ATtiny sensor temperatures
  for (uint8_t i = 0; i < 3; i++) {
    if (board.temp_attiny[i] > board.temp_high_limit) {
      violation = true;
      reason = "ATtiny sensor " + String(i) + " over limit: " + 
               String(board.temp_attiny[i], 1) + "Ã‚Â°C";
      break;
    }
    if (board.temp_attiny[i] < board.temp_low_limit) {
      violation = true;
      reason = "ATtiny sensor " + String(i) + " under limit: " + 
               String(board.temp_attiny[i], 1) + "Ã‚Â°C";
      break;
    }
  }
  
  // Check MAX31865 temperatures
  if (!violation) {
    for (uint8_t i = 0; i < 2; i++) {
      if (board.max_detected[i]) {
        if (board.temp_max[i] > board.temp_high_limit) {
          violation = true;
          reason = "MAX31865 sensor " + String(i) + " over limit: " + 
                   String(board.temp_max[i], 1) + "°C";
          break;
        }
        if (board.temp_max[i] < board.temp_low_limit) {
          violation = true;
          reason = "MAX31865 sensor " + String(i) + " under limit: " + 
                   String(board.temp_max[i], 1) + "°C";
          break;
        }
      }
    }
  }
  
  // Check status byte for errors
  if (!violation && (board.status & 0x01)) {
    violation = true;
    reason = "ATtiny temperature sensor fault";
  }
  
  if (violation) {
    Serial.print("!!! SAFETY VIOLATION - Board ");
    Serial.print(board_idx);
    Serial.print(": ");
    Serial.println(reason);
    
    // Shut down this board (PWM to 0, NOT polarity reversal)
    hardware->setPWM(board.address, 0);
    board.pwm_duty = 0;
    board.control_enabled = false;
  }
  
  return violation;
}

bool ControlManager::checkSafety(BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  if (!run_state.active) return false;
  
  bool any_violation = false;
  
  for (uint8_t i = 0; i < num_boards; i++) {
    if (!run_state.boards_running[i]) continue;
    
    if (checkBoardSafety(boards[i], i)) {
      any_violation = true;
      run_state.boards_running[i] = false;
    }
  }
  
  // Check if all boards stopped
  if (any_violation) {
    bool any_running = false;
    for (uint8_t i = 0; i < num_boards; i++) {
      if (run_state.boards_running[i]) {
        any_running = true;
        break;
      }
    }
    
    if (!any_running) {
      Serial.println("All boards stopped due to safety violations");
      run_state.active = false;
      return true;  // Emergency shutdown
    }
  }
  
  return any_violation;
}

bool ControlManager::checkATtinySafety(BoardConfig* boards, uint8_t num_boards, RunState& run_state) {
  bool any_overheat = false;
  float max_temp = 0;
  
  for (uint8_t i = 0; i < num_boards; i++) {
    if (!boards[i].enabled) continue;
    
    // Check all 3 ATtiny sensors (MOSFET, Inductor1, Inductor2)
    for (uint8_t sensor = 0; sensor < 3; sensor++) {
      float temp = boards[i].temp_attiny[sensor];
      
      // Track maximum temperature
      if (temp > max_temp) {
        max_temp = temp;
      }
      
      // Check for emergency temperature
      if (temp > FAN_EMERGENCY_TEMP) {
        any_overheat = true;
        
        const char* sensor_names[] = {"MOSFET", "Inductor1", "Inductor2"};
        Serial.print("!!! ATtiny OVERHEAT - Board ");
        Serial.print(i);
        Serial.print(", ");
        Serial.print(sensor_names[sensor]);
        Serial.print(": ");
        Serial.print(temp, 1);
        Serial.println("Ã‚Â°C");
      }
    }
  }
  
  // Emergency fan control
  if (any_overheat) {
    if (!emergencyFanMode) {
      Serial.println("!!! EMERGENCY FAN MODE ACTIVATED !!!");
      emergencyFanMode = true;
      
      // Stop all boards
      emergencyStop(boards, num_boards, run_state);
    }
    
    // Full fan speed
    hardware->setFanSpeed(FAN_EMERGENCY_SPEED);
    return true;
    
  } else if (emergencyFanMode) {
    // Check if we can exit emergency mode
    if (max_temp < FAN_EMERGENCY_RESET) {
      Serial.println("Temperature normalized - Emergency fan mode deactivated");
      emergencyFanMode = false;
      hardware->setFanSpeed(FAN_MIN_SPEED);  // Return to minimum speed
      return false;
    } else {
      // Still cooling down
      hardware->setFanSpeed(FAN_EMERGENCY_SPEED);
      return true;
    }
  }
  
  return false;
}
