#ifndef STORAGE_H
#define STORAGE_H

#include <stdint.h>

void initStorage();

// Volume
void saveVolume(uint8_t volume);
uint8_t loadVolume();

// Brightness
void saveBrightness(uint8_t brightness);
uint8_t loadBrightness();

// Theme
void saveTheme(uint8_t theme);
uint8_t loadTheme(uint8_t defaultTheme);

#endif