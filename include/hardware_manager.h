/*
 * Hardware Manager
 * Handles I2C and SPI communications with sensors and ATtiny boards
 */

#ifndef HARDWARE_MANAGER_H
#define HARDWARE_MANAGER_H

#include <Wire.h>
#include <SPI.h>
#include <Adafruit_MAX31865.h>
#include "data_structures.h"
#include "config.h"

class HardwareManager {
public:
  HardwareManager();
  ~HardwareManager();
  
  // Initialize hardware
  void begin();
  
  // Board detection
  uint8_t detectBoards(BoardConfig* boards);
  
  // MAX31865 detection - now uses CS pins from board config
  void detectMAX31865Sensors(BoardConfig* boards, uint8_t num_boards);
  
  // Get sensor index from board and side (handles dynamic CS assignment)
  int8_t getSensorIndex(uint8_t board_idx, uint8_t side, const BoardConfig* boards);
  
  // Initialize MAX31865 sensor on specific CS pin
  bool initMAX31865(int8_t cs_pin);
  
  // Get list of detected CS pins
  uint8_t getDetectedCSPins(int8_t* cs_pins_out, uint8_t max_pins);
  
  // Control functions
  bool setPWM(uint8_t address, uint8_t duty);
  bool setRelay(uint8_t address, bool reversed);
  
  // Sensor reading
  bool readATtinySensors(uint8_t address, float temps[3], uint8_t& sensor_count);
  bool readATtinyROMs(uint8_t address, uint8_t roms[3][8]);  // Read ROM addresses
  bool readMAX31865(uint8_t sensor_idx, float& temperature);
  
  // Read all sensors (separated for different purposes)
  void readAllMAX31865Sensors(BoardConfig* boards, uint8_t num_boards);  // For control
  void readAllATtinySensors(BoardConfig* boards, uint8_t num_boards);    // For safety
  
  // I2C helper functions
  bool writeRegister(uint8_t addr, uint8_t reg, uint8_t value);
  bool readRegister(uint8_t addr, uint8_t reg, uint8_t* value);
  bool readRegisters(uint8_t addr, uint8_t reg, uint8_t* buffer, uint8_t len);
  
  // Fan control
  void initFan();
  void setFanSpeed(uint8_t percent);  // 0-100%
  uint8_t getFanSpeed();

private:
  Adafruit_MAX31865* maxSensors[TOTAL_MAX_SENSORS];
  int8_t maxCS[TOTAL_MAX_SENSORS];  // CS pins for each sensor slot
  bool maxInitialized[TOTAL_MAX_SENSORS];  // Track which sensors are initialized
  
  bool spiInitialized;
  bool i2cInitialized;
  uint8_t currentFanSpeed;
};

#endif // HARDWARE_MANAGER_H
