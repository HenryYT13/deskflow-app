/*
 * DeskFlow AirPlay 1 (RAOP) Receiver Core
 *
 * Adapted from squeezelite-esp32/components/raop (MIT License,
 * Copyright (c) 2019-2020 Philippe <philippe_44@outlook.com>) and
 * HairTunes (MIT License, Copyright (c) 2011 James Laird).
 *
 * Protocol: AirPlay 1 (RAOP) over RTSP/1.0 (TCP 5000) + UDP RTP (ALAC / L16 PCM)
 * Discovery: mDNS _raop._tcp (<MAC>@DeskFlow)
 * Crypto: ESP-IDF Mbed TLS 3.x (RSA-2048 OAEP/PKCS#1 v1.5 + AES-128-CBC)
 */

#ifndef DESKFLOW_AIRPLAY_RAOP_H
#define DESKFLOW_AIRPLAY_RAOP_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "airplay_dmap.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DF_RAOP_SAMPLE_RATE 44100U
#define DF_RAOP_DEFAULT_PORT 5000U

typedef enum {
  DF_RAOP_EVT_CONNECTED = 0,
  DF_RAOP_EVT_SETUP = 1,      // Session audio setup (allocate jitter buffer)
  DF_RAOP_EVT_PLAY = 2,       // Audio playback started/resumed
  DF_RAOP_EVT_PAUSE = 3,      // Audio paused/flushed
  DF_RAOP_EVT_STOP = 4,       // Session ended / disconnected
  DF_RAOP_EVT_VOLUME = 5,     // Volume update in dB (-144.0 mute, -30.0..0.0)
  DF_RAOP_EVT_METADATA = 6,   // DMAP track metadata (title/artist/album)
  DF_RAOP_EVT_PROGRESS = 7    // Playback progress (pos_sec, dur_sec)
} df_raop_event_type_t;

typedef struct {
  df_raop_event_type_t type;
  const char *codec_name;     // "ALAC" or "PCM L16"
  const char *client_ip;      // Dotted IPv4 string when available
  float volume_db;            // Valid on DF_RAOP_EVT_VOLUME
  df_dmap_metadata_t meta;    // Valid on DF_RAOP_EVT_METADATA
  uint32_t position_sec;      // Valid on DF_RAOP_EVT_PROGRESS
  uint32_t duration_sec;      // Valid on DF_RAOP_EVT_PROGRESS
  // On DF_RAOP_EVT_SETUP, callback may populate jitter_buf / jitter_buf_bytes (PSRAM)
  uint8_t **jitter_buf_out;
  size_t *jitter_buf_bytes_out;
} df_raop_event_t;

typedef struct {
  uint32_t packets_received;
  uint32_t packets_resent;
  uint32_t packets_dropped;
  uint32_t silence_frames;
  uint32_t rtp_buffered_frames;
  uint32_t rtp_capacity_frames;
} df_raop_stats_t;

typedef enum {
  DF_DACP_PLAYPAUSE = 0,
  DF_DACP_PLAY = 1,
  DF_DACP_PAUSE = 2,
  DF_DACP_NEXT = 3,
  DF_DACP_PREV = 4,
  DF_DACP_VOLUME_UP = 5,
  DF_DACP_VOLUME_DOWN = 6
} df_raop_dacp_cmd_t;

typedef struct {
  bool has_headers;
  bool discovered;
  uint16_t port;
  uint32_t cmds_sent;
  uint32_t cmds_ok;
  uint32_t cmds_failed;
} df_raop_dacp_status_t;

typedef bool (*df_raop_event_cb_t)(void *user_ctx, const df_raop_event_t *evt);
typedef void (*df_raop_pcm_cb_t)(void *user_ctx,
                                 const int16_t *stereo_pcm,
                                 size_t stereo_frames);

typedef struct df_raop_ctx df_raop_ctx_t;

typedef struct {
  const char *device_name;    // e.g. "DeskFlow"
  uint16_t rtsp_port;         // Default 5000
  uint32_t local_ipv4;        // Network byte order
  uint8_t mac[6];
  void *user_ctx;
  df_raop_event_cb_t event_cb;
  df_raop_pcm_cb_t pcm_cb;
} df_raop_config_t;

typedef struct {
  uint32_t lock_timeouts;
  uint32_t rtsp_stack_hwm_bytes;
  uint32_t rtp_stack_hwm_bytes;
  uint32_t dacp_stack_hwm_bytes;
} df_raop_runtime_diag_t;

df_raop_ctx_t *df_raop_start(const df_raop_config_t *cfg);
void df_raop_stop(df_raop_ctx_t *ctx);
void df_raop_update_network(df_raop_ctx_t *ctx, uint32_t local_ipv4, const uint8_t mac[6]);
void df_raop_disconnect_session(df_raop_ctx_t *ctx);
bool df_raop_get_stats(const df_raop_ctx_t *ctx, df_raop_stats_t *out_stats);
bool df_raop_get_runtime_diag(const df_raop_ctx_t *ctx, df_raop_runtime_diag_t *out_diag);
bool df_raop_is_mdns_registered(const df_raop_ctx_t *ctx);

// Non-blocking DACP remote playback control
bool df_raop_send_dacp(df_raop_ctx_t *ctx, df_raop_dacp_cmd_t cmd);
bool df_raop_get_dacp_status(const df_raop_ctx_t *ctx, df_raop_dacp_status_t *out_status);

// Pure formatting & matching helpers (also unit-tested on host)
void df_raop_format_instance_name(char *out,
                                  size_t out_cap,
                                  const uint8_t mac[6],
                                  const char *device_name);
const char *df_raop_dacp_cmd_name(df_raop_dacp_cmd_t cmd);
bool df_raop_dacp_instance_matches(const char *instance_name, const char *dacp_id);
int df_raop_format_dacp_request(char *out,
                                size_t out_cap,
                                const char *cmd,
                                const char *host_ip,
                                uint16_t port,
                                const char *active_remote);

#ifdef __cplusplus
}
#endif

#endif  // DESKFLOW_AIRPLAY_RAOP_H
