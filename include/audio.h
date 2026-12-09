#ifndef AUDIO_H
#define AUDIO_H

#include <Arduino.h>

// Initialize the MAX98357A amplifier
void initAudio();

// Update audio playback
void updateAudio();

// Sound functions
void playStartupSound();
void playNotificationSound();
void playAlarmSound();

// Set speaker volume (0–100%)
void setAudioVolume(uint8_t volume);

// Stop any currently playing sound
void stopAudio();

#endif