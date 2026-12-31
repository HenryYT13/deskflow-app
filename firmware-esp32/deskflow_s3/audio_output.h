#ifndef DESKFLOW_AUDIO_OUTPUT_H
#define DESKFLOW_AUDIO_OUTPUT_H

#include <Arduino.h>

// Unified DeskFlow sound output boundary.
// When DESKFLOW_ENABLE_AUDIO && DESKFLOW_ENABLE_EXTERNAL_SPEAKER are enabled,
// UI beeps, Morse code, MIDI melodies, alarms, focus chimes, and startup/shutdown
// cues synthesize non-blocking soft-enveloped PCM into AudioManager -> MAX98357A.
// When disabled, all calls transparently fall back to the legacy piezo buzzer pin.
void deskflowAudioTone(uint16_t frequencyHz);
void deskflowAudioTonePreempt(uint16_t frequencyHz);
void deskflowAudioStopTone();

#endif  // DESKFLOW_AUDIO_OUTPUT_H
