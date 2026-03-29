/*
 * Control Manager
 * Handles PID control and safety monitoring
 */

#ifndef CONTROL_MANAGER_H
#define CONTROL_MANAGER_H

#include "data_structures.h"
#include "hardware_manager.h"

class ControlManager {
public:
  ControlManager(HardwareManager* hardware);
  
  // PID control update (called periodically during run)
  void updatePID(BoardConfig* boards, uint8_t num_boards, const RunState& run_state);
  
  // Safety checks (returns true if emergency shutdown triggered)
  bool checkSafety(BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  
  // Check ATtiny sensors and manage emergency fan (returns true if emergency mode active)
  bool checkATtinySafety(BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  
  // Start run - initialize boards
  bool startRun(BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  
  // Stop run - shut down all boards
  void stopRun(BoardConfig* boards, uint8_t num_boards, RunState& run_state);
  
  // Emergency stop - immediate shutdown
  void emergencyStop(BoardConfig* boards, uint8_t num_boards, RunState& run_state);

private:
  HardwareManager* hardware;
  bool emergencyFanMode;  // Track if we're in emergency cooling mode
  
  // PID calculation for single board
  void calculatePID(BoardConfig& board, unsigned long now);
  
  // Check if single board violates safety limits
  bool checkBoardSafety(BoardConfig& board, uint8_t board_idx);
};

#endif // CONTROL_MANAGER_H
