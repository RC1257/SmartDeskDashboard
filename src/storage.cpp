#include <Arduino.h>
#include <Preferences.h>

#include "storage.h"

namespace
{
    Preferences preferences;
    bool storageReady = false;
}

// Initialize nonvolatile storage
void initStorage()
{
    Serial.println("Initializing Storage...");

    storageReady = preferences.begin("dashboard", false);

    if(storageReady)
    {
        Serial.println("Storage initialized successfully.");
    }
    else
    {
        Serial.println("ERROR: Storage initialization failed.");
    }
}

// Volume
void saveVolume(uint8_t volume)
{
    if(!storageReady) return;

    preferences.putUChar("volume", volume);
}

uint8_t loadVolume()
{
    if(!storageReady) return 50;

    return preferences.getUChar("volume", 50);
}

// Brightness
void saveBrightness(uint8_t brightness)
{
    if(!storageReady) return;

    preferences.putUChar("brightness", brightness);
}

uint8_t loadBrightness()
{
    if(!storageReady) return 50;

    return preferences.getUChar("brightness", 50);
}

// Theme
void saveTheme(uint8_t theme)
{
    if(!storageReady) return;

    preferences.putUChar("theme", theme);
}

uint8_t loadTheme(uint8_t defaultTheme)
{
    if(!storageReady) return defaultTheme;

    return preferences.getUChar("theme", defaultTheme);
}