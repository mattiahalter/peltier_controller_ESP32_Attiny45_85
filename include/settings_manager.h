/*
 * Settings Manager
 * Handles loading/saving settings to/from JSON files
 */

#ifndef SETTINGS_MANAGER_H
#define SETTINGS_MANAGER_H

#include "data_structures.h"
#include <FS.h>
#include <SPIFFS.h>

class SettingsManager {
public:
  SettingsManager();
  
  // Initialize SPIFFS
  bool begin();
  
  // Load settings from JSON file
  bool loadSettings(SystemSettings& settings);
  
  // Save settings to JSON file
  bool saveSettings(const SystemSettings& settings);
  
  // Load default settings
  bool loadDefaultSettings(SystemSettings& settings);
  
  // Save default settings template
  bool saveDefaultSettings();
  
  // Check if settings file exists
  bool settingsExist();
  
  // Reset to defaults
  bool resetToDefaults(SystemSettings& settings);

private:
  bool initialized;
  
  // Helper to create default settings structure
  void createDefaultSettings(SystemSettings& settings);
};

#endif // SETTINGS_MANAGER_H
