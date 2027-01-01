/*
 * Minimal DMAP (Digital Media Access Protocol) parser for AirPlay 1 metadata.
 * Extracts UTF-8 track title (minm), artist (asar), and album (asal) from
 * application/x-dmap-tagged RTSP SET_PARAMETER payloads.
 *
 * Inspired by libdmap / squeezelite-esp32 dmap_parser (MIT License).
 */

#ifndef DESKFLOW_AIRPLAY_DMAP_H
#define DESKFLOW_AIRPLAY_DMAP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
  char title[96];
  char artist[96];
  char album[96];
  bool has_title;
  bool has_artist;
  bool has_album;
} df_dmap_metadata_t;

/**
 * Parse a DMAP binary payload (typically wrapped in an 'mlit' container).
 * Returns true if at least one recognized metadata field was extracted.
 */
bool df_dmap_parse_metadata(const uint8_t *buf, size_t len, df_dmap_metadata_t *out);

#ifdef __cplusplus
}
#endif

#endif  // DESKFLOW_AIRPLAY_DMAP_H
