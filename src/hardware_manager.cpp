/*
 * Hardware Manager Implementation
 */

#include "hardware_manager.h"

HardwareManager::HardwareManager() : spiInitialized(false), i2cInitialized(false), currentFanSpeed(0) {
  // Initialize sensor pointers and CS pins
  for (uint8_t i = 0; i < TOTAL_MAX_SENSORS; i++) {
    maxSensors[i] = nullptr;
    maxCS[i] = -1;
    maxInitialized[i] = false;
  }
}

HardwareManager::~HardwareManager() {
  // Clean up MAX31865 objects
  for (uint8_t i = 0; i < TOTAL_MAX_SENSORS; i++) {
    if (maxSensors[i] != nullptr) {
      delete maxSensors[i];
      maxSensors[i] = nullptr;
    }
  }
}

void HardwareManager::begin() {
  // Initialize I2C
  Serial.println("Initializing I2C...");
  Wire.begin(I2C_SDA, I2C_SCL);
  Wire.setClock(I2C_FREQ);
  Wire.setTimeOut(500);  // 500ms timeout
  i2cInitialized = true;
  
  Serial.print("I2C initialized at ");
  Serial.print(I2C_FREQ / 1000);
  Serial.println(" kHz");
  
  // Initialize SPI
  Serial.println("Initializing SPI...");
  SPI.begin(MAX_SPI_SCLK, MAX_SPI_MISO, MAX_SPI_MOSI);
  spiInitialized = true;
  
  // Initialize fan
  if (FAN_PWM >= 0) {
    Serial.println("Initializing fan control...");
    initFan();
  }
}

void HardwareManager::initFan() {
  // Configure LEDC PWM for fan control
  ledcSetup(FAN_PWM_CHANNEL, FAN_PWM_FREQ, FAN_PWM_RESOLUTION);
  ledcAttachPin(FAN_PWM, FAN_PWM_CHANNEL);
  
  // Start fan at minimum speed
  setFanSpeed(FAN_MIN_SPEED);
  
  Serial.print("Fan control initialized on GPIO ");
  Serial.print(FAN_PWM);
  Serial.print(" at ");
  Serial.print(FAN_PWM_FREQ / 1000);
  Serial.println(" kHz");
}

void HardwareManager::setFanSpeed(uint8_t percent) {
  if (FAN_PWM < 0) return;
  
  // Constrain to limits
  if (percent > 0 && percent < FAN_MIN_SPEED) {
    percent = FAN_MIN_SPEED;  // Prevent fan stall
  }
  if (percent > FAN_MAX_SPEED) {
    percent = FAN_MAX_SPEED;
  }
  
  currentFanSpeed = percent;
  
  // Convert percentage to duty cycle (0-255 for 8-bit)
  uint8_t duty = (uint16_t)percent * 255 / 100;
  ledcWrite(FAN_PWM_CHANNEL, duty);
  
  Serial.print("Fan speed set to ");
  Serial.print(percent);
  Serial.println("%");
}

uint8_t HardwareManager::getFanSpeed() {
  return currentFanSpeed;
}

uint8_t HardwareManager::detectBoards(BoardConfig* boards) {
  Serial.println("Scanning for ATtiny boards...");
  uint8_t num_boards = 0;
  
  uint8_t default_addresses[MAX_BOARDS] = {0x20, 0x21, 0x22, 0x23};
  int8_t default_cs_low[MAX_BOARDS] = {5, 13, 16, 25};    // Default low side CS pins
  int8_t default_cs_high[MAX_BOARDS] = {33, 14, 17, 26};  // Default high side CS pins
  
  for (uint8_t i = 0; i < MAX_BOARDS; i++) {
    Wire.beginTransmission(default_addresses[i]);
    uint8_t error = Wire.endTransmission();
    
    if (error == 0) {
      // Board found!
      boards[num_boards].address = default_addresses[i];
      boards[num_boards].enabled = true;
      boards[num_boards].pwm_duty = 0;
      boards[num_boards].relay_reversed = false;
      boards[num_boards].control_enabled = false;
      boards[num_boards].target_temp = 25.0;
      boards[num_boards].control_sensor = 0;
      boards[num_boards].control_mode = MODE_HEATING;
      boards[num_boards].pid_integral = 0;
      boards[num_boards].pid_last_error = 0;
      boards[num_boards].pid_last_time = 0;
      
      // Initialize CS pins (will be loaded from settings later)
      boards[num_boards].cs_pins[0] = default_cs_low[i];
      boards[num_boards].cs_pins[1] = default_cs_high[i];
      
      // Initialize temperature readings
      for (uint8_t j = 0; j < 3; j++) {
        boards[num_boards].temp_attiny[j] = 0;
      }
      for (uint8_t j = 0; j < 2; j++) {
        boards[num_boards].temp_max[j] = 0;
        boards[num_boards].max_detected[j] = false;
      }
      //initalize manual settings
      //manual settings
      boards[num_boards].manual_pwm = 0;
      boards[num_boards].manual_polarity = false;
      boards[num_boards].manual_on = false;
      
      Serial.print("Found board ");
      Serial.print(num_boards);
      Serial.print(" at address 0x");
      Serial.println(default_addresses[i], HEX);
      
      // Immediately set PWM to 0 for safety
      writeRegister(default_addresses[i], REG_PWM_DUTY, 0);
      Serial.println("  PWM set to 0 (safety)");
      
      // Read sensor count from ATtiny
      delay(50);
      uint8_t count;
      if (readRegister(default_addresses[i], REG_SENSOR_COUNT, &count)) {
        boards[num_boards].attiny_sensors = count;
        Serial.print("  ATtiny reports ");
        Serial.print(count);
        Serial.println(" DS18B20 sensors");
      } else {
        boards[num_boards].attiny_sensors = 0;
      }
      
      // Read ROM addresses
      delay(50);
      if (readATtinyROMs(default_addresses[i], boards[num_boards].rom_attiny)) {
        Serial.println("  ROM addresses read successfully");
      } else {
        Serial.println("  Failed to read ROM addresses");
      }
      
      num_boards++;
    }
  }
  
  Serial.print("Total boards detected: ");
  Serial.println(num_boards);
  return num_boards;
}

bool HardwareManager::initMAX31865(int8_t cs_pin) {
  if (cs_pin < 0) return false;
  
  // Find a free sensor slot
  int8_t slot = -1;
  for (uint8_t i = 0; i < TOTAL_MAX_SENSORS; i++) {
    if (maxCS[i] == cs_pin && maxInitialized[i]) {
      // Already initialized on this CS pin
      return true;
    }
    if (maxCS[i] == -1 && slot == -1) {
      // Found free slot
      slot = i;
    }
  }
  
  if (slot == -1) {
    Serial.println("ERROR: No free sensor slots!");
    return false;
  }
  
  // Create sensor object
  maxSensors[slot] = new Adafruit_MAX31865(cs_pin);
  maxCS[slot] = cs_pin;
  
  // Try to initialize
  if (!maxSensors[slot]->begin(MAX31865_2WIRE)) {
    delete maxSensors[slot];
    maxSensors[slot] = nullptr;
    maxCS[slot] = -1;
    return false;
  }
   // Clear any existing faults
   maxSensors[slot]->clearFault();
   delay(50);
   
   // Read fault register to check communication
   uint8_t fault = maxSensors[slot]->readFault();
   Serial.print(" Fault=0x");
   Serial.print(fault, HEX);
   
   // Try to read temperature
   uint16_t rtd = maxSensors[slot]->readRTD();
   Serial.print(" RTD=");
   Serial.print(rtd);
   
   float temp = maxSensors[slot]->temperature(RNOMINAL, RREF);
   Serial.print(" Temp=");
   Serial.print(temp, 1);
   Serial.print("C");
   
   // Check if reading is valid
   if (temp > -50 && temp < 150 && rtd > 0) {
     Serial.print(" - OK for pin:");
     Serial.println(cs_pin);

   } else {
    delete maxSensors[slot];
    maxSensors[slot] = nullptr;
    maxCS[slot] = -1;
    return false;
   }
  
  
  maxInitialized[slot] = true;
  return true;
}

int8_t HardwareManager::getSensorIndex(uint8_t board_idx, uint8_t side, const BoardConfig* boards) {
  if (board_idx >= MAX_BOARDS || side > 1) return -1;
  
  int8_t cs_pin = boards[board_idx].cs_pins[side];
  if (cs_pin < 0) return -1;
  
  // Find sensor with this CS pin
  for (uint8_t i = 0; i < TOTAL_MAX_SENSORS; i++) {
    if (maxCS[i] == cs_pin && maxInitialized[i]) {
      return i;
    }
  }
  
  return -1;
}

uint8_t HardwareManager::getDetectedCSPins(int8_t* cs_pins_out, uint8_t max_pins) {
  uint8_t count = 0;
  
  for (uint8_t i = 0; i < TOTAL_MAX_SENSORS && count < max_pins; i++) {
    if (maxInitialized[i] && maxCS[i] >= 0) {
      // Check if this CS pin is already in the list
      bool already_added = false;
      for (uint8_t j = 0; j < count; j++) {
        if (cs_pins_out[j] == maxCS[i]) {
          already_added = true;
          break;
        }
      }
      
      if (!already_added) {
        cs_pins_out[count++] = maxCS[i];
      }
    }
  }
  
  return count;
}

void HardwareManager::detectMAX31865Sensors(BoardConfig* boards, uint8_t num_boards) {
  Serial.println("Detecting MAX31865 sensors...");
  
  // CRITICAL: Ensure display CS is HIGH to release SPI bus
  pinMode(TFT_CS, OUTPUT);
  digitalWrite(TFT_CS, HIGH);
  delay(50);
  Serial.println("Display CS set HIGH to release SPI bus");
  
  // Detect sensors based on all possible pins
  for (uint8_t available_cs_pin_index = 0; available_cs_pin_index < NUM_AVAILABLE_CS_PINS; available_cs_pin_index++) 
  {
    uint8_t cs_pin=AVAILABLE_CS_PINS[available_cs_pin_index];
    // Initialize sensor on this CS pin
    if (!initMAX31865(cs_pin)) {
      Serial.print(" FAILED to initialize MAX31865 for pin: ");
      Serial.println(cs_pin);

    }
  }
   

  // confirm sensors based on board CS pin assignments
  for (uint8_t board = 0; board < num_boards; board++) {
    Serial.print("Board ");
    Serial.print(board);
    Serial.println(" sensor detection:");
    
    for (uint8_t side = 0; side < 2; side++) {
      int8_t cs_pin = boards[board].cs_pins[side];
      
      if (cs_pin < 0) {
        Serial.print("  ");
        Serial.print(side == 0 ? "LOW" : "HIGH");
        Serial.println(" side: No CS pin assigned");
        boards[board].max_detected[side] = false;
        continue;
      }
      
      Serial.print("  ");
      Serial.print(side == 0 ? "LOW" : "HIGH");
      Serial.print(" side (GPIO");
      Serial.print(cs_pin);
      Serial.println(")...");
      
      // Initialize sensor on this CS pin
     // if (!initMAX31865(cs_pin)) {
     //   Serial.println(" FAILED to initialize");
     //   boards[board].max_detected[side] = false;
      //  continue;
     // }
      
      // Get sensor index
      int8_t sensor_idx = getSensorIndex(board, side, boards);
      if (sensor_idx < 0) {
        Serial.println(" ERROR: Sensor not found");
        boards[board].max_detected[side] = false;
        continue;
      }
      else
      {
        boards[board].max_detected[side] = true;

      }
      
      delay(100);
      
    //   // Clear any existing faults
    //   maxSensors[sensor_idx]->clearFault();
    //   delay(50);
      
    //   // Read fault register to check communication
    //   uint8_t fault = maxSensors[sensor_idx]->readFault();
    //   Serial.print(" Fault=0x");
    //   Serial.print(fault, HEX);
      
    //   // Try to read temperature
    //   uint16_t rtd = maxSensors[sensor_idx]->readRTD();
    //   Serial.print(" RTD=");
    //   Serial.print(rtd);
      
    //   float temp = maxSensors[sensor_idx]->temperature(RNOMINAL, RREF);
    //   Serial.print(" Temp=");
    //   Serial.print(temp, 1);
    //   Serial.print("C");
      
    //   // Check if reading is valid
    //   if (temp > -50 && temp < 150 && rtd > 0) {
    //     boards[board].max_detected[side] = true;
    //     Serial.println(" - OK");
    //   } else {
    //     boards[board].max_detected[side] = false;
    //     Serial.println(" - INVALID READING");
    //   }
     }
  }
  
  // Check board availability (requires BOTH sensors)
  Serial.println("\nChecking board availability (requires BOTH sensors assigned & detected):");
  for (uint8_t board = 0; board < num_boards; board++) {
    bool has_both_assigned = (boards[board].cs_pins[0] >= 0) && (boards[board].cs_pins[1] >= 0);
    bool has_both_detected = boards[board].max_detected[0] && boards[board].max_detected[1];
    
    if (has_both_assigned && has_both_detected) {
      boards[board].enabled = true;
      Serial.print("  Board ");
      Serial.print(board);
      Serial.println(" - AVAILABLE (both sensors OK)");
    } else {
      boards[board].enabled = false;
      Serial.print("  Board ");
      Serial.print(board);
      Serial.print(" - UNAVAILABLE (");
      if (!has_both_assigned) {
        Serial.print("CS pins not assigned");
      } else if (!boards[board].max_detected[0] && !boards[board].max_detected[1]) {
        Serial.print("both sensors missing");
      } else if (!boards[board].max_detected[0]) {
        Serial.print("LOW side missing");
      } else {
        Serial.print("HIGH side missing");
      }
      Serial.println(")");
    }
  }
}

bool HardwareManager::writeRegister(uint8_t addr, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(value);
  return (Wire.endTransmission() == 0);
}

bool HardwareManager::readRegister(uint8_t addr, uint8_t reg, uint8_t* value) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.endTransmission(true);
  delay(10);
  
  if (Wire.requestFrom(addr, (size_t)1, true) > 0) {
    if (Wire.available()) {
      *value = Wire.read();
      return true;
    }
  }
  return false;
}

bool HardwareManager::readRegisters(uint8_t addr, uint8_t reg, uint8_t* buffer, uint8_t len) {
  for (uint8_t i = 0; i < len; i++) {
    if (!readRegister(addr, reg + i, &buffer[i])) {
      return false;
    }
    delay(10);
  }
  return true;
}

bool HardwareManager::setPWM(uint8_t address, uint8_t duty) {
  return writeRegister(address, REG_PWM_DUTY, duty);
}

bool HardwareManager::setRelay(uint8_t address, bool reversed) {
  return writeRegister(address, REG_RELAY_STATE, reversed ? 1 : 0);
}

bool HardwareManager::readATtinySensors(uint8_t address, float temps[3], uint8_t& sensor_count) {
  // Trigger temperature read
  if (!writeRegister(address, CMD_READ_TEMP, 1)) {
    return false;
  }
  
  delay(800);  // Wait for DS18B20 conversion
  
  // Read sensor count
  if (!readRegister(address, REG_SENSOR_COUNT, &sensor_count)) {
    return false;
  }
  delay(50);
  // Read temperature data
  uint8_t temp_data[6];
  if (!readRegisters(address, REG_TEMP_MOSFET_L, temp_data, 6)) {
    return false;
  }
  
  // Convert to temperatures
  int16_t raw1 = (temp_data[1] << 8) | temp_data[0];
  int16_t raw2 = (temp_data[3] << 8) | temp_data[2];
  int16_t raw3 = (temp_data[5] << 8) | temp_data[4];
  
  temps[0] = (float)raw1 / 16.0;
  temps[1] = (float)raw2 / 16.0;
  temps[2] = (float)raw3 / 16.0;
  
  return true;
}

bool HardwareManager::readATtinyROMs(uint8_t address, uint8_t roms[3][8]) {
  // Read ROM addresses for all 3 sensors from ATtiny
  // Sensor 1 ROM (MOSFET): registers 0x08-0x0F
  // Sensor 2 ROM (Inductor 1): registers 0x18-0x1F  
  // Sensor 3 ROM (Inductor 2): registers 0x28-0x2F
  
  uint8_t rom_registers[3] = {REG_ROM_MOSFET, REG_ROM_INDUCTOR1, REG_ROM_INDUCTOR2};
  
  for (uint8_t sensor = 0; sensor < 3; sensor++) {
    if (!readRegisters(address, rom_registers[sensor], roms[sensor], 8)) {
      // Failed to read, clear ROM
      for (uint8_t i = 0; i < 8; i++) {
        roms[sensor][i] = 0;
      }
      return false;
    }
  }
  
  return true;
}

bool HardwareManager::readMAX31865(uint8_t sensor_idx, float& temperature) {
  if (sensor_idx >= TOTAL_MAX_SENSORS || maxSensors[sensor_idx] == nullptr) {
    return false;
  }
  
  temperature = maxSensors[sensor_idx]->temperature(RNOMINAL, RREF);
  
  // Check for faults
  uint8_t fault = maxSensors[sensor_idx]->readFault();
  if (fault != 0) {
    Serial.print("MAX31865 fault on sensor CS= ");
    Serial.print(maxCS[sensor_idx]);
    Serial.print(": 0x");
    Serial.println(fault, HEX);
    maxSensors[sensor_idx]->clearFault();
    return false;
  }
  
  return true;
}

void HardwareManager::readAllMAX31865Sensors(BoardConfig* boards, uint8_t num_boards) {
  // Read only MAX31865 sensors for temperature control
  for (uint8_t board = 0; board < num_boards; board++) {
    if (!boards[board].enabled) continue;
    
    // Read MAX31865 sensors (for control) using board-specific CS pins
    for (uint8_t sensor = 0; sensor < 2; sensor++) {
      if (boards[board].max_detected[sensor]) {
        int8_t sensor_idx = getSensorIndex(board, sensor, boards);
        if (sensor_idx >= 0) {
          float temp;
          if (readMAX31865(sensor_idx, temp)) {
            boards[board].temp_max[sensor] = temp;
          }
        }
      }
    }
  }
}

void HardwareManager::readAllATtinySensors(BoardConfig* boards, uint8_t num_boards) {
  // Read ATtiny sensors for safety monitoring
  // IMPORTANT: Read these regardless of board.enabled since they're for safety
  
  // OPTIMIZATION: Trigger all conversions first, then wait once
  for (uint8_t board = 0; board < num_boards; board++) {
    writeRegister(boards[board].address, CMD_READ_TEMP, 1);
  }
  
  // Wait for DS18B20 conversion (all boards triggered simultaneously)
  delay(800);
  
  // Now read all boards
  for (uint8_t board = 0; board < num_boards; board++) {
    uint8_t addr = boards[board].address;
    
    // Read sensor count
    uint8_t count;
    if (!readRegister(addr, REG_SENSOR_COUNT, &count)) {
      boards[board].attiny_sensors = 0;
      continue;
    }
    delay(50);

    // Read temperature data
    uint8_t temp_data[6];
    if (!readRegisters(addr, REG_TEMP_MOSFET_L, temp_data, 6)) {
      continue;
    }
    
    // Convert to temperatures
    int16_t raw1 = (temp_data[1] << 8) | temp_data[0];
    int16_t raw2 = (temp_data[3] << 8) | temp_data[2];
    int16_t raw3 = (temp_data[5] << 8) | temp_data[4];
    
    float temps[3];
    temps[0] = (float)raw1 / 16.0;
    temps[1] = (float)raw2 / 16.0;
    temps[2] = (float)raw3 / 16.0;
    
    boards[board].attiny_sensors = count;
    for (uint8_t i = 0; i < 3; i++) {
      boards[board].temp_attiny[i] = temps[i];
    }
    
    Serial.print("Board ");
    Serial.print(board);
    Serial.print(" ATtiny temps: ");
    Serial.print(temps[0], 1);
    Serial.print("C, ");
    Serial.print(temps[1], 1);
    Serial.print("C, ");
    Serial.print(temps[2], 1);
    Serial.println("C");
    
    // Read status
    readRegister(addr, REG_STATUS, &boards[board].status);
  }
}
