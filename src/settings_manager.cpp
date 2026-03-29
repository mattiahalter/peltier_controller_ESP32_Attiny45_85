/*
 * Settings Manager Implementation
 */

#include "settings_manager.h"
#include "config.h"
#include <ArduinoJson.h>

// Default values
#define DEFAULT_TEMP_HIGH    80.0
#define DEFAULT_TEMP_LOW     -10.0
#define DEFAULT_DELTA_MAX    30.0
#define DEFAULT_KP           2.0
#define DEFAULT_KI           0.0
#define DEFAULT_KD           0.0
#define DEFAULT_MANUAL_PWM           40
#define DEFAULT_MANUAL_POLARITY           0

SettingsManager::SettingsManager() : initialized(false) {}

bool SettingsManager::begin() {
  if (!SPIFFS.begin(true)) {
    Serial.println("ERROR: Failed to mount SPIFFS");
    return false;
  }
  
  initialized = true;
  Serial.println("SPIFFS initialized");
  
  // List files for debugging
  File root = SPIFFS.open("/");
  File file = root.openNextFile();
  Serial.println("Files in SPIFFS:");
  while (file) {
    Serial.print("  ");
    Serial.print(file.name());
    Serial.print(" (");
    Serial.print(file.size());
    Serial.println(" bytes)");
    file = root.openNextFile();
  }
  
  return true;
}

void SettingsManager::createDefaultSettings(SystemSettings& settings) {
  settings.num_boards = MAX_BOARDS;
  
  int8_t default_cs_low[MAX_BOARDS] = {5, 13, 16, 25};
  int8_t default_cs_high[MAX_BOARDS] = {33, 14, 17, 26};
  
  for (uint8_t i = 0; i < MAX_BOARDS; i++) {
    settings.boards[i].address = 0x20 + i;  // 0x20, 0x21, 0x22, 0x23
    settings.boards[i].cs_pin_low = default_cs_low[i];
    settings.boards[i].cs_pin_high = default_cs_high[i];
    settings.boards[i].temp_high_limit = DEFAULT_TEMP_HIGH;
    settings.boards[i].temp_low_limit = DEFAULT_TEMP_LOW;
    settings.boards[i].delta_limit = DEFAULT_DELTA_MAX;
    settings.boards[i].pid_kp = DEFAULT_KP;
    settings.boards[i].pid_ki = DEFAULT_KI;
    settings.boards[i].pid_kd = DEFAULT_KD;
    settings.boards[i].manual_pwm = DEFAULT_MANUAL_PWM;
    settings.boards[i].manual_polarity = DEFAULT_MANUAL_POLARITY;
  }
}

bool SettingsManager::loadDefaultSettings(SystemSettings& settings) {
  Serial.println("Loading default settings...");
  
  // Try to load from default settings file first
  if (SPIFFS.exists(DEFAULT_SETTINGS_FILE)) {
    File file = SPIFFS.open(DEFAULT_SETTINGS_FILE, "r");
    if (file) {
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, file);
      file.close();
      
      if (!error) {
        Serial.println("Loaded default settings from file");
        settings.num_boards = doc["num_boards"] | MAX_BOARDS;
        
        for (uint8_t i = 0; i < MAX_BOARDS; i++) {
          JsonObject board = doc["boards"][i];
          settings.boards[i].address = board["address"] | (0x20 + i);
          settings.boards[i].cs_pin_low = board["cs_pin_low"] | AVAILABLE_CS_PINS[i * 2];
          settings.boards[i].cs_pin_high = board["cs_pin_high"] | AVAILABLE_CS_PINS[i * 2 + 1];
          settings.boards[i].temp_high_limit = board["temp_high_limit"] | DEFAULT_TEMP_HIGH;
          settings.boards[i].temp_low_limit = board["temp_low_limit"] | DEFAULT_TEMP_LOW;
          settings.boards[i].delta_limit = board["delta_limit"] | DEFAULT_DELTA_MAX;
          settings.boards[i].pid_kp = board["pid_kp"] | DEFAULT_KP;
          settings.boards[i].pid_ki = board["pid_ki"] | DEFAULT_KI;
          settings.boards[i].pid_kd = board["pid_kd"] | DEFAULT_KD;
          settings.boards[i].manual_pwm = board["manual_pwm"] | DEFAULT_MANUAL_PWM;
          settings.boards[i].manual_polarity = board["manual_polarity"] | DEFAULT_MANUAL_POLARITY;
        }
        return true;
      }
    }
  }
  
  // If file doesn't exist or error, create from hardcoded defaults
  Serial.println("Creating hardcoded default settings");
  createDefaultSettings(settings);
  return true;
}

bool SettingsManager::saveDefaultSettings() {
  if (!initialized) return false;
  
  Serial.println("Saving default settings template...");
  
  JsonDocument doc;
  
  doc["num_boards"] = MAX_BOARDS;
  doc["comment"] = "Default settings for Peltier Controller";
  
  JsonArray boards = doc["boards"].to<JsonArray>();
  
  for (uint8_t i = 0; i < MAX_BOARDS; i++) {
    JsonObject board = boards.add<JsonObject>();
    board["address"] = 0x20 + i;
    board["cs_pin_low"] = AVAILABLE_CS_PINS[i * 2];
    board["cs_pin_high"] = AVAILABLE_CS_PINS[i * 2 + 1];
    board["temp_high_limit"] = DEFAULT_TEMP_HIGH;
    board["temp_low_limit"] = DEFAULT_TEMP_LOW;
    board["delta_limit"] = DEFAULT_DELTA_MAX;
    board["pid_kp"] = DEFAULT_KP;
    board["pid_ki"] = DEFAULT_KI;
    board["pid_kd"] = DEFAULT_KD;
    board["manual_pwm"] = DEFAULT_MANUAL_PWM;
    board["manual_polarity"] = DEFAULT_MANUAL_POLARITY;

  }
  
  File file = SPIFFS.open(DEFAULT_SETTINGS_FILE, "w");
  if (!file) {
    Serial.println("ERROR: Failed to open default settings file for writing");
    return false;
  }
  
  serializeJsonPretty(doc, file);
  file.close();
  
  Serial.println("Default settings saved");
  return true;
}

bool SettingsManager::loadSettings(SystemSettings& settings) {
  if (!initialized) return false;
  
  Serial.println("Loading user settings...");
  
  if (!SPIFFS.exists(SETTINGS_FILE)) {
    Serial.println("Settings file doesn't exist, using defaults");
    return loadDefaultSettings(settings);
  }
  
  File file = SPIFFS.open(SETTINGS_FILE, "r");
  if (!file) {
    Serial.println("ERROR: Failed to open settings file");
    return loadDefaultSettings(settings);
  }
  
  JsonDocument doc;
  DeserializationError error = deserializeJson(doc, file);
  file.close();
  
  if (error) {
    Serial.print("ERROR: Failed to parse settings JSON: ");
    Serial.println(error.c_str());
    return loadDefaultSettings(settings);
  }
  
  settings.num_boards = doc["num_boards"] | MAX_BOARDS;
  
  for (uint8_t i = 0; i < MAX_BOARDS; i++) {
    JsonObject board = doc["boards"][i];
    settings.boards[i].address = board["address"] | (0x20 + i);
    settings.boards[i].cs_pin_low = board["cs_pin_low"] | AVAILABLE_CS_PINS[i * 2];
    settings.boards[i].cs_pin_high = board["cs_pin_high"] | AVAILABLE_CS_PINS[i * 2 + 1];
    settings.boards[i].temp_high_limit = board["temp_high_limit"] | DEFAULT_TEMP_HIGH;
    settings.boards[i].temp_low_limit = board["temp_low_limit"] | DEFAULT_TEMP_LOW;
    settings.boards[i].delta_limit = board["delta_limit"] | DEFAULT_DELTA_MAX;
    settings.boards[i].pid_kp = board["pid_kp"] | DEFAULT_KP;
    settings.boards[i].pid_ki = board["pid_ki"] | DEFAULT_KI;
    settings.boards[i].pid_kd = board["pid_kd"] | DEFAULT_KD;
    settings.boards[i].manual_pwm = board["manual_pwm"] | DEFAULT_MANUAL_PWM;
    settings.boards[i].manual_polarity = board["manual_polarity"] | DEFAULT_MANUAL_POLARITY;


  }
  
  Serial.println("User settings loaded successfully");
  return true;
}

bool SettingsManager::saveSettings(const SystemSettings& settings) {
  if (!initialized) return false;
  
  Serial.println("Saving user settings...");
  
  JsonDocument doc;
  
  doc["num_boards"] = settings.num_boards;
  doc["saved_at"] = millis();
  
  JsonArray boards = doc["boards"].to<JsonArray>();
  
  for (uint8_t i = 0; i < MAX_BOARDS; i++) {
    JsonObject board = boards.add<JsonObject>();
    board["address"] = settings.boards[i].address;
    board["cs_pin_low"] = settings.boards[i].cs_pin_low;
    board["cs_pin_high"] = settings.boards[i].cs_pin_high;
    board["temp_high_limit"] = settings.boards[i].temp_high_limit;
    board["temp_low_limit"] = settings.boards[i].temp_low_limit;
    board["delta_limit"] = settings.boards[i].delta_limit;
    board["pid_kp"] = settings.boards[i].pid_kp;
    board["pid_ki"] = settings.boards[i].pid_ki;
    board["pid_kd"] = settings.boards[i].pid_kd;
    board["manual_pwm"] = settings.boards[i].manual_pwm;
    board["manual_polarity"] = settings.boards[i].manual_polarity;
    
  }
  
  File file = SPIFFS.open(SETTINGS_FILE, "w");
  if (!file) {
    Serial.println("ERROR: Failed to open settings file for writing");
    return false;
  }
  
  serializeJsonPretty(doc, file);
  file.close();
  
  Serial.println("User settings saved successfully");
  
  // Debug: print what was saved
  Serial.println("Saved settings:");
  serializeJsonPretty(doc, Serial);
  Serial.println();
  
  return true;
}

bool SettingsManager::settingsExist() {
  if (!initialized) return false;
  return SPIFFS.exists(SETTINGS_FILE);
}

bool SettingsManager::resetToDefaults(SystemSettings& settings) {
  Serial.println("Resetting to default settings...");
  
  // Delete user settings file
  if (SPIFFS.exists(SETTINGS_FILE)) {
    SPIFFS.remove(SETTINGS_FILE);
    Serial.println("Deleted user settings file");
  }
  
  // Load defaults
  return loadDefaultSettings(settings);
}
