#ifndef DESKFLOW_AUDIO_OUTPUT_H
#define DESKFLOW_AUDIO_OUTPUT_H

#include <Arduino.h>

// Unified DeskFlow sound output boundary (ESP32 Classic).
// Routes tones through AudioManager/MAX98357A when external speaker is enabled,
// and retains the legacy piezo buzzer on BUZZER_PIN when disabled.
void deskflowAudioTone(uint16_t frequencyHz);
void deskflowAudioTonePreempt(uint16_t frequencyHz);
void deskflowAudioStopTone();

#endif  // DESKFLOW_AUDIO_OUTPUT_H
