/*
 * DeskFlow AirPlay 1 (RAOP) Receiver Core
 *
 * Adapted from squeezelite-esp32/components/raop (MIT License,
 * Copyright (c) 2019-2020 Philippe <philippe_44@outlook.com>) and
 * HairTunes (MIT License, Copyright (c) 2011 James Laird).
 *
 * Uses ESP-IDF Mbed TLS 3.x (RSA-2048 + AES-128-CBC) and espressif/mdns.
 */

#ifndef DESKFLOW_HOST_TEST
#include "s3_hardware_config.h"
#endif

#include "airplay_raop.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

void df_raop_format_instance_name(char *out,
                                  size_t out_cap,
                                  const uint8_t mac[6],
                                  const char *device_name) {
  if (!out || out_cap == 0) return;
  const char *name = (device_name && device_name[0]) ? device_name : "DeskFlow";
  snprintf(out, out_cap, "%02X%02X%02X%02X%02X%02X@%s",
           mac[0], mac[1], mac[2], mac[3], mac[4], mac[5], name);
  out[out_cap - 1] = '\0';
}

const char *df_raop_dacp_cmd_name(df_raop_dacp_cmd_t cmd) {
  switch (cmd) {
    case DF_DACP_PLAYPAUSE:   return "playpause";
    case DF_DACP_PLAY:        return "play";
    case DF_DACP_PAUSE:       return "pause";
    case DF_DACP_NEXT:        return "nextitem";
    case DF_DACP_PREV:        return "previtem";
    case DF_DACP_VOLUME_UP:   return "volumeup";
    case DF_DACP_VOLUME_DOWN: return "volumedown";
    default:                  return NULL;
  }
}

bool df_raop_dacp_instance_matches(const char *instance_name, const char *dacp_id) {
  if (!instance_name || !dacp_id || !dacp_id[0]) return false;
  const size_t nlen = strlen(dacp_id);
  for (const char *p = instance_name; *p; ++p) {
    size_t i = 0;
    while (i < nlen && p[i] &&
           tolower((unsigned char)p[i]) == tolower((unsigned char)dacp_id[i])) {
      ++i;
    }
    if (i == nlen) return true;
  }
  return false;
}

int df_raop_format_dacp_request(char *out,
                                size_t out_cap,
                                const char *cmd,
                                const char *host_ip,
                                uint16_t port,
                                const char *active_remote) {
  if (!out || out_cap == 0 || !cmd || !cmd[0] || !host_ip || !host_ip[0] ||
      port == 0 || !active_remote || !active_remote[0]) {
    if (out && out_cap > 0) out[0] = '\0';
    return -1;
  }
  int n = snprintf(out, out_cap,
                   "GET /ctrl-int/1/%s HTTP/1.1\r\n"
                   "Host: %s:%u\r\n"
                   "Active-Remote: %s\r\n"
                   "Connection: close\r\n\r\n",
                   cmd, host_ip, (unsigned)port, active_remote);
  if (n < 0 || (size_t)n >= out_cap) {
    out[out_cap - 1] = '\0';
    return -1;
  }
  return n;
}

#if defined(ESP32) && defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY && !defined(DESKFLOW_HOST_TEST)

#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <strings.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <lwip/inet.h>
#include <sys/select.h>
#include <sys/socket.h>

#include <esp_log.h>
#include <esp_random.h>
#include <esp_timer.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/semphr.h>
#include <freertos/task.h>
#include <mbedtls/aes.h>
#include <mbedtls/base64.h>
#include <mbedtls/pk.h>
#include <mbedtls/rsa.h>
#include <mdns.h>

#include "airplay_alac.h"

#define DF_RAOP_TAG "DF_RAOP"

#define DF_RTSP_STACK_BYTES (12 * 1024)
#define DF_RTP_STACK_BYTES  (8 * 1024)
#define DF_DACP_STACK_BYTES (4 * 1024)
#define DF_DACP_QUEUE_LEN   8
#define DF_RTSP_MAX_HEADERS 24
#define DF_RTSP_MAX_BODY    8192
#define DF_RTP_MAX_PACKET   1600
#define DF_RTP_DEFAULT_FRAME_SIZE 352
#define DF_RTP_MAX_FRAMES   256
#define DF_RTP_PREBUFFER_FRAMES 22
#define DF_RTP_MAX_MISSING_WAIT 38
#define DF_RTP_RESEND_RETRY_MS  120
#define DF_RTP_STALL_TIMEOUT_MS 15000
#define DF_LOCK_TIMEOUT_MS      250
#define DF_DACP_MDNS_TIMEOUT_MS 1000

static bool df_sem_take_bounded(SemaphoreHandle_t sem,
                                uint32_t timeout_ms,
                                volatile uint32_t *timeout_counter) {
  if (!sem) return false;
  if (xSemaphoreTake(sem, pdMS_TO_TICKS(timeout_ms)) == pdTRUE) {
    return true;
  }
  if (timeout_counter) {
    (*timeout_counter)++;
  }
  return false;
}

// Standard widely-published AirPort Express 2048-bit RSA interoperability key
// used by independent AirPlay 1 (RAOP) receivers (Shairport, Squeezelite-ESP32).
static const char DF_RAOP_RSA_KEY_PEM[] =
    "-----BEGIN RSA PRIVATE KEY-----\n"
    "MIIEpQIBAAKCAQEA59dE8qLieItsH1WgjrcFRKj6eUWqi+bGLOX1HL3U3GhC/j0Qg90u3sG/1CUt\n"
    "wC5vOYvfDmFI6oSFXi5ELabWJmT2dKHzBJKa3k9ok+8t9ucRqMd6DZHJ2YCCLlDRKSKv6kDqnw4U\n"
    "wPdpOMXziC/AMj3Z/lUVX1G7WSHCAWKf1zNS1eLvqr+boEjXuBOitnZ/bDzPHrTOZz0Dew0uowxf\n"
    "/+sG+NCK3eQJVxqcaJ/vEHKIVd2M+5qL71yJQ+87X6oV3eaYvt3zWZYD6z5vYTcrtij2VZ9Zmni/\n"
    "UAaHqn9JdsBWLUEpVviYnhimNVvYFZeCXg/IdTQ+x4IRdiXNv5hEewIDAQABAoIBAQDl8Axy9XfW\n"
    "BLmkzkEiqoSwF0PsmVrPzH9KsnwLGH+QZlvjWd8SWYGN7u1507HvhF5N3drJoVU3O14nDY4TFQAa\n"
    "LlJ9VM35AApXaLyY1ERrN7u9ALKd2LUwYhM7Km539O4yUFYikE2nIPscEsA5ltpxOgUGCY7b7ez5\n"
    "NtD6nL1ZKauw7aNXmVAvmJTcuPxWmoktF3gDJKK2wxZuNGcJE0uFQEG4Z3BrWP7yoNuSK3dii2jm\n"
    "lpPHr0O/KnPQtzI3eguhe0TwUem/eYSdyzMyVx/YpwkzwtYL3sR5k0o9rKQLtvLzfAqdBxBurciz\n"
    "aaA/L0HIgAmOit1GJA2saMxTVPNhAoGBAPfgv1oeZxgxmotiCcMXFEQEWflzhWYTsXrhUIuz5jFu\n"
    "a39GLS99ZEErhLdrwj8rDDViRVJ5skOp9zFvlYAHs0xh92ji1E7V/ysnKBfsMrPkk5KSKPrnjndM\n"
    "oPdevWnVkgJ5jxFuNgxkOLMuG9i53B4yMvDTCRiIPMQ++N2iLDaRAoGBAO9v//mU8eVkQaoANf0Z\n"
    "oMjW8CN4xwWA2cSEIHkd9AfFkftuv8oyLDCG3ZAf0vrhrrtkrfa7ef+AUb69DNggq4mHQAYBp7L+\n"
    "k5DKzJrKuO0r+R0YbY9pZD1+/g9dVt91d6LQNepUE/yY2PP5CNoFmjedpLHMOPFdVgqDzDFxU8hL\n"
    "AoGBANDrr7xAJbqBjHVwIzQ4To9pb4BNeqDndk5Qe7fT3+/H1njGaC0/rXE0Qb7q5ySgnsCb3DvA\n"
    "cJyRM9SJ7OKlGt0FMSdJD5KG0XPIpAVNwgpXXH5MDJg09KHeh0kXo+QA6viFBi21y340NonnEfdf\n"
    "54PX4ZGS/Xac1UK+pLkBB+zRAoGAf0AY3H3qKS2lMEI4bzEFoHeK3G895pDaK3TFBVmD7fV0Zhov\n"
    "17fegFPMwOII8MisYm9ZfT2Z0s5Ro3s5rkt+nvLAdfC/PYPKzTLalpGSwomSNYJcB9HNMlmhkGzc\n"
    "1JnLYT4iyUyx6pcZBmCd8bD0iwY/FzcgNDaUmbX9+XDvRA0CgYEAkE7pIPlE71qvfJQgoA9em0gI\n"
    "LAuE4Pu13aKiJnfft7hIjbK+5kyb3TysZvoyDnb3HOKvInK7vXbKuU4ISgxB2bB3HcYzQMGsz1qJ\n"
    "2gG0N5hvJpzwwhbhXqFKA4zaaSrw622wDniAK5MlIE0tIAKKP4yxNGjoD2QYjhBGuhvkWKY=\n"
    "-----END RSA PRIVATE KEY-----";

static uint32_t df_now_ms(void) {
  return (uint32_t)(esp_timer_get_time() / 1000ULL);
}

static int df_mbedtls_rng(void *ctx, unsigned char *out, size_t len) {
  (void)ctx;
  esp_fill_random(out, len);
  return 0;
}

static bool df_seq_lt(uint16_t a, uint16_t b) {
  return (int16_t)(b - a) > 0;
}

// ----------------------------------------------------------------------------
// RTP / Audio Decode / Jitter Buffer Session
// ----------------------------------------------------------------------------

typedef struct {
  int16_t *pcm;
  uint16_t frames;
  uint8_t ready;
  uint32_t last_resend_ms;
} df_rtp_slot_t;

typedef struct {
  volatile bool running;
  volatile bool playing;
  volatile bool flushed;
  TaskHandle_t task;
  SemaphoreHandle_t lock;
  volatile uint32_t lock_timeouts;

  struct in_addr peer;
  int sock_data;
  int sock_ctrl;
  int sock_time;
  uint16_t lport_data;
  uint16_t lport_ctrl;
  uint16_t lport_time;
  uint16_t rport_ctrl;
  uint16_t rport_time;

  bool has_crypto;
  uint8_t aes_iv[16];
  mbedtls_aes_context aes;
  uint8_t *decrypt_buf;

  bool is_alac;
  alac_file *alac;
  uint32_t frame_size;

  uint8_t *ext_jitter_buf;
  bool owns_jitter_buf;
  uint32_t slot_count;
  df_rtp_slot_t slots[DF_RTP_MAX_FRAMES];

  bool synced;
  bool buffering;
  bool has_flush_seq;
  uint16_t flush_seq;
  uint16_t ab_read;
  uint16_t ab_write;
  uint32_t last_pkt_ms;
  uint32_t last_ntp_ms;

  df_raop_stats_t stats;
  void *user_ctx;
  df_raop_pcm_cb_t pcm_cb;
  df_raop_event_cb_t event_cb;
} df_rtp_session_t;

static int df_bind_udp_port(uint16_t *port_out) {
  int fd = socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) return -1;

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(*port_out);

  if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    close(fd);
    return -1;
  }
  socklen_t len = sizeof(addr);
  if (getsockname(fd, (struct sockaddr *)&addr, &len) == 0) {
    *port_out = ntohs(addr.sin_port);
  }
  return fd;
}

static void df_rtp_send_timing_req(df_rtp_session_t *rtp) {
  if (!rtp || rtp->sock_time < 0 || rtp->rport_time == 0) return;
  uint8_t req[32];
  memset(req, 0, sizeof(req));
  req[0] = 0x80;
  req[1] = 0x52 | 0x80;
  req[2] = 0x00;
  req[3] = 0x07;
  uint32_t now = htonl(df_now_ms());
  memcpy(req + 28, &now, 4);

  struct sockaddr_in dst;
  memset(&dst, 0, sizeof(dst));
  dst.sin_family = AF_INET;
  dst.sin_addr = rtp->peer;
  dst.sin_port = htons(rtp->rport_time);
  sendto(rtp->sock_time, req, sizeof(req), MSG_DONTWAIT, (struct sockaddr *)&dst, sizeof(dst));
}

static void df_rtp_send_resend_req(df_rtp_session_t *rtp, uint16_t first_seq, uint16_t count) {
  if (!rtp || rtp->sock_ctrl < 0 || rtp->rport_ctrl == 0 || count == 0) return;
  if (count > 16) count = 16;
  uint8_t req[8];
  req[0] = 0x80;
  req[1] = 0x55 | 0x80;
  uint16_t one = htons(1);
  uint16_t f = htons(first_seq);
  uint16_t c = htons(count);
  memcpy(req + 2, &one, 2);
  memcpy(req + 4, &f, 2);
  memcpy(req + 6, &c, 2);

  struct sockaddr_in dst;
  memset(&dst, 0, sizeof(dst));
  dst.sin_family = AF_INET;
  dst.sin_addr = rtp->peer;
  dst.sin_port = htons(rtp->rport_ctrl);
  if (sendto(rtp->sock_ctrl, req, sizeof(req), MSG_DONTWAIT, (struct sockaddr *)&dst, sizeof(dst)) == sizeof(req)) {
    rtp->stats.packets_resent += count;
  }
}

static uint16_t df_rtp_decode_payload(df_rtp_session_t *rtp,
                                      int16_t *dst_pcm,
                                      const uint8_t *payload,
                                      int len) {
  if (!rtp || !dst_pcm || !payload || len <= 0 || len > DF_RTP_MAX_PACKET) return 0;

  const uint8_t *src = payload;
  if (rtp->has_crypto && rtp->decrypt_buf) {
    int aes_len = len & ~0x0F;
    uint8_t iv[16];
    memcpy(iv, rtp->aes_iv, sizeof(iv));
    if (aes_len > 0) {
      mbedtls_aes_crypt_cbc(&rtp->aes, MBEDTLS_AES_DECRYPT, (size_t)aes_len, iv, payload, rtp->decrypt_buf);
    }
    if (len > aes_len) {
      memcpy(rtp->decrypt_buf + aes_len, payload + aes_len, (size_t)(len - aes_len));
    }
    src = rtp->decrypt_buf;
  }

  if (rtp->is_alac && rtp->alac) {
    int out_bytes = (int)(rtp->frame_size * 4);
    alac_decode_frame(rtp->alac, (unsigned char *)src, dst_pcm, &out_bytes);
    if (out_bytes < 0) return 0;
    uint16_t frames = (uint16_t)(out_bytes / 4);
    if (frames > rtp->frame_size) frames = (uint16_t)rtp->frame_size;
    return frames;
  }

  // Uncompressed L16 big-endian stereo PCM (cn=0)
  uint16_t frames = (uint16_t)(len / 4);
  if (frames > rtp->frame_size) frames = (uint16_t)rtp->frame_size;
  for (uint16_t i = 0; i < frames * 2; ++i) {
    uint16_t be = ((uint16_t)src[i * 2] << 8) | src[i * 2 + 1];
    dst_pcm[i] = (int16_t)be;
  }
  return frames;
}

static void df_rtp_drain_locked(df_rtp_session_t *rtp) {
  static int16_t silence_pcm[DF_RTP_DEFAULT_FRAME_SIZE * 2];
  if (!rtp->synced || !rtp->pcm_cb) return;

  uint16_t queued = (uint16_t)(rtp->ab_write - rtp->ab_read + 1);
  if (rtp->buffering) {
    if (queued < DF_RTP_PREBUFFER_FRAMES) {
      rtp->stats.rtp_buffered_frames = queued;
      return;
    }
    rtp->buffering = false;
    rtp->playing = true;
    if (rtp->event_cb) {
      df_raop_event_t evt;
      memset(&evt, 0, sizeof(evt));
      evt.type = DF_RAOP_EVT_PLAY;
      evt.codec_name = rtp->is_alac ? "ALAC" : "PCM L16";
      rtp->event_cb(rtp->user_ctx, &evt);
    }
  }

  const uint32_t now = df_now_ms();
  int drained = 0;
  while (drained < 8 && !df_seq_lt(rtp->ab_write, rtp->ab_read)) {
    uint16_t dist = (uint16_t)(rtp->ab_write - rtp->ab_read);
    df_rtp_slot_t *slot = &rtp->slots[rtp->ab_read % rtp->slot_count];
    if (slot->ready) {
      rtp->pcm_cb(rtp->user_ctx, slot->pcm, slot->frames);
      slot->ready = 0;
      rtp->ab_read++;
      drained++;
    } else if (dist >= DF_RTP_MAX_MISSING_WAIT) {
      // Packet permanently lost: conceal with silence and advance.
      size_t sf = (rtp->frame_size <= DF_RTP_DEFAULT_FRAME_SIZE) ? rtp->frame_size : DF_RTP_DEFAULT_FRAME_SIZE;
      rtp->pcm_cb(rtp->user_ctx, silence_pcm, sf);
      rtp->stats.silence_frames++;
      rtp->stats.packets_dropped++;
      rtp->ab_read++;
      drained++;
    } else {
      if (now - slot->last_resend_ms >= DF_RTP_RESEND_RETRY_MS) {
        slot->last_resend_ms = now;
        df_rtp_send_resend_req(rtp, rtp->ab_read, 1);
      }
      break;
    }
  }

  rtp->stats.rtp_buffered_frames = df_seq_lt(rtp->ab_write, rtp->ab_read)
                                       ? 0U
                                       : (uint32_t)(uint16_t)(rtp->ab_write - rtp->ab_read + 1);
}

static void df_rtp_put_packet(df_rtp_session_t *rtp,
                              uint16_t seqno,
                              const uint8_t *payload,
                              int len) {
  if (!rtp || !rtp->lock) return;
  if (!df_sem_take_bounded(rtp->lock, DF_LOCK_TIMEOUT_MS, &rtp->lock_timeouts)) return;

  if (rtp->has_flush_seq && df_seq_lt(seqno, rtp->flush_seq)) {
    xSemaphoreGive(rtp->lock);
    return;
  }

  if (!rtp->synced) {
    for (uint32_t i = 0; i < rtp->slot_count; ++i) {
      rtp->slots[i].ready = 0;
      rtp->slots[i].last_resend_ms = 0;
    }
    rtp->ab_read = seqno;
    rtp->ab_write = (uint16_t)(seqno - 1);
    rtp->synced = true;
    rtp->buffering = true;
    rtp->has_flush_seq = false;
  }

  if (df_seq_lt(seqno, rtp->ab_read)) {
    // Late duplicate packet
    xSemaphoreGive(rtp->lock);
    return;
  }

  uint16_t span = (uint16_t)(seqno - rtp->ab_read);
  if (span >= rtp->slot_count) {
    // Severe gap/jump: realign read head safely
    for (uint32_t i = 0; i < rtp->slot_count; ++i) {
      rtp->slots[i].ready = 0;
    }
    rtp->ab_read = seqno;
    rtp->ab_write = (uint16_t)(seqno - 1);
    rtp->buffering = true;
  } else if (df_seq_lt((uint16_t)(rtp->ab_write + 1), seqno)) {
    uint16_t miss_first = (uint16_t)(rtp->ab_write + 1);
    uint16_t miss_cnt = (uint16_t)(seqno - miss_first);
    if (miss_cnt > 0 && miss_cnt <= 16) {
      uint32_t now = df_now_ms();
      for (uint16_t k = 0; k < miss_cnt; ++k) {
        df_rtp_slot_t *ms = &rtp->slots[(uint16_t)(miss_first + k) % rtp->slot_count];
        ms->ready = 0;
        ms->last_resend_ms = now;
      }
      df_rtp_send_resend_req(rtp, miss_first, miss_cnt);
    }
  }

  df_rtp_slot_t *slot = &rtp->slots[seqno % rtp->slot_count];
  uint16_t frames = df_rtp_decode_payload(rtp, slot->pcm, payload, len);
  if (frames > 0) {
    slot->frames = frames;
    slot->ready = 1;
    rtp->stats.packets_received++;
    if (df_seq_lt(rtp->ab_write, seqno) || rtp->ab_write == (uint16_t)(seqno - 1)) {
      rtp->ab_write = seqno;
    }
    df_rtp_drain_locked(rtp);
  }

  xSemaphoreGive(rtp->lock);
}

static void df_rtp_task(void *arg) {
  df_rtp_session_t *rtp = (df_rtp_session_t *)arg;
  uint8_t *pkt = (uint8_t *)malloc(DF_RTP_MAX_PACKET);
  if (!pkt) {
    rtp->running = false;
    rtp->task = NULL;
    vTaskDelete(NULL);
    return;
  }

  rtp->last_pkt_ms = df_now_ms();
  rtp->last_ntp_ms = 0;
  df_rtp_send_timing_req(rtp);

  int max_fd = rtp->sock_data;
  if (rtp->sock_ctrl > max_fd) max_fd = rtp->sock_ctrl;
  if (rtp->sock_time > max_fd) max_fd = rtp->sock_time;

  while (rtp->running) {
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(rtp->sock_data, &rfds);
    FD_SET(rtp->sock_ctrl, &rfds);
    FD_SET(rtp->sock_time, &rfds);

    struct timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 15000;  // 15 ms tick for prompt drain & clean stop

    int ready = select(max_fd + 1, &rfds, NULL, NULL, &tv);
    const uint32_t now = df_now_ms();

    if (now - rtp->last_ntp_ms >= 3000) {
      rtp->last_ntp_ms = now;
      df_rtp_send_timing_req(rtp);
    }

    if (ready > 0) {
      int fds[3] = {rtp->sock_data, rtp->sock_ctrl, rtp->sock_time};
      for (int i = 0; i < 3; ++i) {
        if (!FD_ISSET(fds[i], &rfds)) continue;
        struct sockaddr_in from;
        socklen_t from_len = sizeof(from);
        ssize_t n = recvfrom(fds[i], pkt, DF_RTP_MAX_PACKET, MSG_DONTWAIT,
                             (struct sockaddr *)&from, &from_len);
        if (n < 4) continue;
        rtp->last_pkt_ms = now;

        uint8_t type = pkt[1] & 0x7F;
        const uint8_t *p = pkt;
        ssize_t plen = n;

        if (type == 0x56 && plen > 16) {
          // Resent audio packet has 4-byte extra header
          p += 4;
          plen -= 4;
          type = 0x60;
        }

        if (type == 0x60 && plen > 12) {
          uint16_t seqno = ((uint16_t)p[2] << 8) | p[3];
          df_rtp_put_packet(rtp, seqno, p + 12, (int)(plen - 12));
        } else if (type == 0x54) {
          // Sync packet — acknowledge by keeping NTP timing fresh
        } else if (type == 0x53) {
          // NTP timing reply
        }
      }
    } else if (rtp->playing) {
      if (df_sem_take_bounded(rtp->lock, DF_LOCK_TIMEOUT_MS, &rtp->lock_timeouts)) {
        df_rtp_drain_locked(rtp);
        xSemaphoreGive(rtp->lock);
      }

      if (now - rtp->last_pkt_ms >= DF_RTP_STALL_TIMEOUT_MS) {
        rtp->playing = false;
        rtp->synced = false;
        if (rtp->event_cb) {
          df_raop_event_t evt;
          memset(&evt, 0, sizeof(evt));
          evt.type = DF_RAOP_EVT_PAUSE;
          rtp->event_cb(rtp->user_ctx, &evt);
        }
      }
    }
  }

  free(pkt);
  rtp->task = NULL;
  vTaskDelete(NULL);
}

static df_rtp_session_t *df_rtp_start(struct in_addr peer,
                                      const uint8_t *aes_key,
                                      const uint8_t *aes_iv,
                                      const char *fmtp_str,
                                      bool is_alac,
                                      uint16_t rport_ctrl,
                                      uint16_t rport_time,
                                      uint8_t *ext_buf,
                                      size_t ext_buf_bytes,
                                      void *user_ctx,
                                      df_raop_event_cb_t event_cb,
                                      df_raop_pcm_cb_t pcm_cb) {
  df_rtp_session_t *rtp = (df_rtp_session_t *)calloc(1, sizeof(df_rtp_session_t));
  if (!rtp) return NULL;

  rtp->peer = peer;
  rtp->sock_data = -1;
  rtp->sock_ctrl = -1;
  rtp->sock_time = -1;
  rtp->rport_ctrl = rport_ctrl;
  rtp->rport_time = rport_time;
  rtp->user_ctx = user_ctx;
  rtp->event_cb = event_cb;
  rtp->pcm_cb = pcm_cb;
  rtp->is_alac = is_alac;
  rtp->frame_size = DF_RTP_DEFAULT_FRAME_SIZE;
  rtp->lock = xSemaphoreCreateMutex();
  if (!rtp->lock) {
    free(rtp);
    return NULL;
  }

  if (aes_key && aes_iv) {
    mbedtls_aes_init(&rtp->aes);
    mbedtls_aes_setkey_dec(&rtp->aes, aes_key, 128);
    memcpy(rtp->aes_iv, aes_iv, 16);
    rtp->has_crypto = true;
    rtp->decrypt_buf = (uint8_t *)malloc(DF_RTP_MAX_PACKET);
    if (!rtp->decrypt_buf) {
      vSemaphoreDelete(rtp->lock);
      free(rtp);
      return NULL;
    }
  }

  if (is_alac) {
    int fmtp[12] = {96, 352, 0, 16, 40, 10, 14, 2, 255, 0, 0, 44100};
    if (fmtp_str && fmtp_str[0]) {
      char copy[128];
      strncpy(copy, fmtp_str, sizeof(copy) - 1);
      copy[sizeof(copy) - 1] = '\0';
      char *saveptr = NULL;
      char *tok = strtok_r(copy, " \t", &saveptr);
      int idx = 0;
      while (tok && idx < 12) {
        fmtp[idx++] = atoi(tok);
        tok = strtok_r(NULL, " \t", &saveptr);
      }
    }
    if (fmtp[1] > 0 && fmtp[1] <= 4096) {
      rtp->frame_size = (uint32_t)fmtp[1];
    }
    rtp->alac = df_alac_create_from_fmtp(fmtp);
    if (!rtp->alac) {
      if (rtp->decrypt_buf) free(rtp->decrypt_buf);
      if (rtp->has_crypto) mbedtls_aes_free(&rtp->aes);
      vSemaphoreDelete(rtp->lock);
      free(rtp);
      return NULL;
    }
  }

  const size_t slot_bytes = rtp->frame_size * 4U;
  uint32_t max_slots = 0;
  if (ext_buf && ext_buf_bytes >= slot_bytes * 32U) {
    rtp->ext_jitter_buf = ext_buf;
    rtp->owns_jitter_buf = false;
    max_slots = (uint32_t)(ext_buf_bytes / slot_bytes);
  } else {
    max_slots = 64;
    rtp->ext_jitter_buf = (uint8_t *)malloc(slot_bytes * max_slots);
    rtp->owns_jitter_buf = true;
  }
  if (!rtp->ext_jitter_buf) {
    if (rtp->alac) alac_free(rtp->alac);
    if (rtp->decrypt_buf) free(rtp->decrypt_buf);
    if (rtp->has_crypto) mbedtls_aes_free(&rtp->aes);
    vSemaphoreDelete(rtp->lock);
    free(rtp);
    return NULL;
  }
  if (max_slots > DF_RTP_MAX_FRAMES) max_slots = DF_RTP_MAX_FRAMES;
  rtp->slot_count = max_slots;
  rtp->stats.rtp_capacity_frames = max_slots;
  for (uint32_t i = 0; i < max_slots; ++i) {
    rtp->slots[i].pcm = (int16_t *)(rtp->ext_jitter_buf + i * slot_bytes);
    rtp->slots[i].ready = 0;
  }

  rtp->sock_data = df_bind_udp_port(&rtp->lport_data);
  rtp->sock_ctrl = df_bind_udp_port(&rtp->lport_ctrl);
  rtp->sock_time = df_bind_udp_port(&rtp->lport_time);
  if (rtp->sock_data < 0 || rtp->sock_ctrl < 0 || rtp->sock_time < 0) {
    if (rtp->sock_data >= 0) close(rtp->sock_data);
    if (rtp->sock_ctrl >= 0) close(rtp->sock_ctrl);
    if (rtp->sock_time >= 0) close(rtp->sock_time);
    if (rtp->owns_jitter_buf) free(rtp->ext_jitter_buf);
    if (rtp->alac) alac_free(rtp->alac);
    if (rtp->decrypt_buf) free(rtp->decrypt_buf);
    if (rtp->has_crypto) mbedtls_aes_free(&rtp->aes);
    vSemaphoreDelete(rtp->lock);
    free(rtp);
    return NULL;
  }

  rtp->running = true;
  BaseType_t ok = xTaskCreatePinnedToCore(df_rtp_task, "df_ap_rtp", DF_RTP_STACK_BYTES,
                                          rtp, 5, &rtp->task, 0);
  if (ok != pdPASS) {
    rtp->running = false;
    close(rtp->sock_data);
    close(rtp->sock_ctrl);
    close(rtp->sock_time);
    if (rtp->owns_jitter_buf) free(rtp->ext_jitter_buf);
    if (rtp->alac) alac_free(rtp->alac);
    if (rtp->decrypt_buf) free(rtp->decrypt_buf);
    if (rtp->has_crypto) mbedtls_aes_free(&rtp->aes);
    vSemaphoreDelete(rtp->lock);
    free(rtp);
    return NULL;
  }

  return rtp;
}

static void df_rtp_flush(df_rtp_session_t *rtp, bool has_seq, uint16_t seqno) {
  if (!rtp || !rtp->lock) return;
  if (!df_sem_take_bounded(rtp->lock, DF_LOCK_TIMEOUT_MS, &rtp->lock_timeouts)) return;
  for (uint32_t i = 0; i < rtp->slot_count; ++i) {
    rtp->slots[i].ready = 0;
  }
  rtp->synced = false;
  rtp->buffering = true;
  rtp->playing = false;
  rtp->has_flush_seq = has_seq;
  rtp->flush_seq = seqno;
  rtp->stats.rtp_buffered_frames = 0;
  xSemaphoreGive(rtp->lock);
}

static void df_rtp_stop(df_rtp_session_t *rtp) {
  if (!rtp) return;
  rtp->running = false;
  for (int i = 0; i < 100 && rtp->task != NULL; ++i) {
    vTaskDelay(pdMS_TO_TICKS(10));
  }
  if (rtp->sock_data >= 0) close(rtp->sock_data);
  if (rtp->sock_ctrl >= 0) close(rtp->sock_ctrl);
  if (rtp->sock_time >= 0) close(rtp->sock_time);
  if (rtp->task != NULL) {
    // Do not free rtp/lock while df_ap_rtp is still exiting to prevent UAF.
    ESP_LOGW(DF_RAOP_TAG, "RTP task did not exit within 1000ms; deferring cleanup");
    return;
  }
  if (rtp->owns_jitter_buf && rtp->ext_jitter_buf) free(rtp->ext_jitter_buf);
  if (rtp->alac) alac_free(rtp->alac);
  if (rtp->decrypt_buf) free(rtp->decrypt_buf);
  if (rtp->has_crypto) mbedtls_aes_free(&rtp->aes);
  if (rtp->lock) vSemaphoreDelete(rtp->lock);
  free(rtp);
}

// ----------------------------------------------------------------------------
// RTSP Server + RSA Crypto + mDNS
// ----------------------------------------------------------------------------

typedef struct {
  char key[32];
  char val[192];
} df_rtsp_hdr_t;

typedef enum {
  DF_DACP_MSG_DISCOVER = 0,
  DF_DACP_MSG_CMD = 1
} df_dacp_msg_type_t;

typedef struct {
  df_dacp_msg_type_t type;
  df_raop_dacp_cmd_t cmd;
} df_dacp_msg_t;

struct df_raop_ctx {
  char device_name[48];
  char instance_name[64];
  uint16_t rtsp_port;
  uint32_t local_ipv4;
  uint8_t mac[6];
  bool mdns_registered;

  int listen_sock;
  volatile bool running;
  volatile bool abort_session;
  TaskHandle_t rtsp_task;
  TaskHandle_t dacp_task;
  QueueHandle_t dacp_queue;
  SemaphoreHandle_t lock;
  volatile uint32_t lock_timeouts;

  void *user_ctx;
  df_raop_event_cb_t event_cb;
  df_raop_pcm_cb_t pcm_cb;

  // Per-session DACP remote control state (protected by ctx->lock)
  bool session_active;
  struct in_addr session_peer;
  char dacp_id[48];
  char active_remote[48];
  struct in_addr dacp_host;
  uint16_t dacp_port;
  bool dacp_discovered;
  uint32_t dacp_cmds_sent;
  uint32_t dacp_cmds_ok;
  uint32_t dacp_cmds_failed;

  // Per-session RTSP state & heap-backed scratch (keeps df_rtsp_task stack tiny)
  bool has_aes_key;
  uint8_t aes_key[16];
  bool has_aes_iv;
  uint8_t aes_iv[16];
  bool is_alac;
  char fmtp[128];
  float last_volume_db;
  df_rtp_session_t *rtp;
  df_rtsp_hdr_t hdrs[DF_RTSP_MAX_HEADERS];
  char line_buf[256];
  char resp_buf[1024];
  char b64_scratch[400];
};

static bool df_raop_rsa_sign_challenge(const uint8_t *in, size_t in_len,
                                       uint8_t *out, size_t *out_len) {
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  int rc = mbedtls_pk_parse_key(&pk, (const unsigned char *)DF_RAOP_RSA_KEY_PEM,
                                sizeof(DF_RAOP_RSA_KEY_PEM), NULL, 0,
                                df_mbedtls_rng, NULL);
  if (rc != 0) {
    mbedtls_pk_free(&pk);
    return false;
  }
  mbedtls_rsa_context *rsa = mbedtls_pk_rsa(pk);
  size_t klen = mbedtls_rsa_get_len(rsa);
  if (klen != 256 || in_len > klen - 11) {
    mbedtls_pk_free(&pk);
    return false;
  }

  // PKCS#1 v1.5 type-1 padding matching OpenSSL RSA_private_encrypt(RSA_PKCS1_PADDING)
  uint8_t block[256];
  block[0] = 0x00;
  block[1] = 0x01;
  size_t ps_len = klen - 3 - in_len;
  memset(block + 2, 0xFF, ps_len);
  block[2 + ps_len] = 0x00;
  memcpy(block + 3 + ps_len, in, in_len);

  rc = mbedtls_rsa_private(rsa, df_mbedtls_rng, NULL, block, out);
  *out_len = (rc == 0) ? klen : 0;
  mbedtls_pk_free(&pk);
  return rc == 0;
}

static bool df_raop_rsa_decrypt_aes_key(const uint8_t *enc, size_t enc_len,
                                        uint8_t out_key[16]) {
  mbedtls_pk_context pk;
  mbedtls_pk_init(&pk);
  int rc = mbedtls_pk_parse_key(&pk, (const unsigned char *)DF_RAOP_RSA_KEY_PEM,
                                sizeof(DF_RAOP_RSA_KEY_PEM), NULL, 0,
                                df_mbedtls_rng, NULL);
  if (rc != 0) {
    mbedtls_pk_free(&pk);
    return false;
  }
  mbedtls_rsa_context *rsa = mbedtls_pk_rsa(pk);
  size_t klen = mbedtls_rsa_get_len(rsa);
  if (enc_len != klen) {
    mbedtls_pk_free(&pk);
    return false;
  }
  mbedtls_rsa_set_padding(rsa, MBEDTLS_RSA_PKCS_V21, MBEDTLS_MD_SHA1);
  uint8_t tmp[256];
  size_t olen = 0;
  rc = mbedtls_rsa_rsaes_oaep_decrypt(rsa, df_mbedtls_rng, NULL, NULL, 0,
                                      &olen, enc, tmp, sizeof(tmp));
  mbedtls_pk_free(&pk);
  if (rc != 0 || olen < 16) return false;
  memcpy(out_key, tmp, 16);
  return true;
}

static size_t df_b64_decode_unpadded(const char *src, uint8_t *dst, size_t dst_cap) {
  if (!src || !dst) return 0;
  size_t slen = strlen(src);
  while (slen > 0 && (src[slen - 1] == '\r' || src[slen - 1] == '\n' || src[slen - 1] == ' ')) {
    slen--;
  }
  size_t padded_len = (slen + 3U) & ~3U;
  if (padded_len == 0 || padded_len > 600) return 0;
  char tmp[604];
  memcpy(tmp, src, slen);
  for (size_t i = slen; i < padded_len; ++i) tmp[i] = '=';
  tmp[padded_len] = '\0';

  size_t olen = 0;
  if (mbedtls_base64_decode(dst, dst_cap, &olen, (const unsigned char *)tmp, padded_len) != 0) {
    return 0;
  }
  return olen;
}

static const char *df_hdr_find(const df_rtsp_hdr_t *hdrs, int count, const char *key) {
  for (int i = 0; i < count; ++i) {
    if (strcasecmp(hdrs[i].key, key) == 0) return hdrs[i].val;
  }
  return NULL;
}

static bool df_recv_exact(df_raop_ctx_t *ctx, int sock, uint8_t *buf, size_t len, int timeout_ms) {
  size_t got = 0;
  uint32_t start = df_now_ms();
  while (got < len) {
    if (ctx && (!ctx->running || ctx->abort_session)) return false;
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(sock, &rfds);
    struct timeval tv = {0, 200000};
    int r = select(sock + 1, &rfds, NULL, NULL, &tv);
    if (r < 0) return false;
    if (r == 0) {
      if ((int)(df_now_ms() - start) >= timeout_ms) return false;
      continue;
    }
    ssize_t n = recv(sock, buf + got, len - got, 0);
    if (n <= 0) return false;
    got += (size_t)n;
  }
  return true;
}

static bool df_drain_exact(df_raop_ctx_t *ctx, int sock, size_t len, int timeout_ms) {
  uint8_t discard[512];
  size_t rem = len;
  while (rem > 0) {
    size_t chunk = (rem > sizeof(discard)) ? sizeof(discard) : rem;
    if (!df_recv_exact(ctx, sock, discard, chunk, timeout_ms)) return false;
    rem -= chunk;
  }
  return true;
}

static int df_recv_line(df_raop_ctx_t *ctx, int sock, char *line, size_t cap, int timeout_ms) {
  size_t pos = 0;
  uint32_t start = df_now_ms();
  while (pos + 1 < cap) {
    if (ctx && (!ctx->running || ctx->abort_session)) return -1;
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(sock, &rfds);
    struct timeval tv = {0, 200000};
    int r = select(sock + 1, &rfds, NULL, NULL, &tv);
    if (r < 0) return -1;
    if (r == 0) {
      if ((int)(df_now_ms() - start) >= timeout_ms) return -1;
      continue;
    }
    char ch = 0;
    ssize_t n = recv(sock, &ch, 1, 0);
    if (n <= 0) return -1;
    if (ch == '\r') continue;
    if (ch == '\n') {
      line[pos] = '\0';
      return (int)pos;
    }
    line[pos++] = ch;
  }
  line[pos] = '\0';
  return (int)pos;
}

static bool df_extract_sdp_value(const char *sdp, const char *key, char *out, size_t out_cap) {
  const char *p = strcasestr(sdp, key);
  if (!p) return false;
  p += strlen(key);
  while (*p == ' ' || *p == ':') p++;
  size_t i = 0;
  while (p[i] && p[i] != '\r' && p[i] != '\n' && i + 1 < out_cap) {
    out[i] = p[i];
    i++;
  }
  out[i] = '\0';
  return i > 0;
}

static bool df_rtsp_handle_request(df_raop_ctx_t *ctx, int sock, struct in_addr peer) {
  char *line = ctx->line_buf;
  int l = df_recv_line(ctx, sock, line, sizeof(ctx->line_buf), 5000);
  if (l <= 0) return false;

  char method[24] = {0};
  if (sscanf(line, "%23s", method) != 1) return false;

  df_rtsp_hdr_t *hdrs = ctx->hdrs;
  int hcount = 0;
  while (true) {
    l = df_recv_line(ctx, sock, line, sizeof(ctx->line_buf), 5000);
    if (l < 0) return false;
    if (l == 0) break;  // End of headers
    char *colon = strchr(line, ':');
    if (colon && hcount < DF_RTSP_MAX_HEADERS) {
      *colon = '\0';
      char *val = colon + 1;
      while (*val == ' ' || *val == '\t') val++;
      strncpy(hdrs[hcount].key, line, sizeof(hdrs[hcount].key) - 1);
      hdrs[hcount].key[sizeof(hdrs[hcount].key) - 1] = '\0';
      strncpy(hdrs[hcount].val, val, sizeof(hdrs[hcount].val) - 1);
      hdrs[hcount].val[sizeof(hdrs[hcount].val) - 1] = '\0';
      hcount++;
    }
  }

  size_t content_len = 0;
  const char *cl = df_hdr_find(hdrs, hcount, "Content-Length");
  if (cl) {
    long v = strtol(cl, NULL, 10);
    if (v > 0) content_len = (size_t)v;
  }

  const char *ctype = df_hdr_find(hdrs, hcount, "Content-Type");
  bool is_image = (ctype && strncasecmp(ctype, "image/", 6) == 0);

  uint8_t *body = NULL;
  if (content_len > 0) {
    if (is_image || content_len > DF_RTSP_MAX_BODY) {
      // Drain large artwork payloads without spiking internal SRAM
      if (!df_drain_exact(ctx, sock, content_len, 8000)) return false;
    } else {
      body = (uint8_t *)malloc(content_len + 1);
      if (!body) {
        if (!df_drain_exact(ctx, sock, content_len, 8000)) return false;
      } else {
        if (!df_recv_exact(ctx, sock, body, content_len, 5000)) {
          free(body);
          return false;
        }
        body[content_len] = '\0';
      }
    }
  }

  char *resp = ctx->resp_buf;
  const size_t resp_cap = sizeof(ctx->resp_buf);
  int rpos = 0;
  bool ok = true;
  bool close_after = false;

  const char *cseq = df_hdr_find(hdrs, hcount, "CSeq");
  if (!cseq) cseq = "1";

  // Capture DACP-ID and Active-Remote headers whenever present (OPTIONS/ANNOUNCE/SETUP/RECORD)
  const char *dacp_id_hdr = df_hdr_find(hdrs, hcount, "DACP-ID");
  const char *active_rem_hdr = df_hdr_find(hdrs, hcount, "Active-Remote");
  if (dacp_id_hdr || active_rem_hdr) {
    bool should_discover = false;
    if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
      if (dacp_id_hdr && dacp_id_hdr[0] &&
          strcasecmp(ctx->dacp_id, dacp_id_hdr) != 0) {
        strncpy(ctx->dacp_id, dacp_id_hdr, sizeof(ctx->dacp_id) - 1);
        ctx->dacp_id[sizeof(ctx->dacp_id) - 1] = '\0';
        ctx->dacp_discovered = false;
        ctx->dacp_port = 0;
        should_discover = true;
      }
      if (active_rem_hdr && active_rem_hdr[0]) {
        strncpy(ctx->active_remote, active_rem_hdr, sizeof(ctx->active_remote) - 1);
        ctx->active_remote[sizeof(ctx->active_remote) - 1] = '\0';
      }
      if (ctx->dacp_id[0] && ctx->active_remote[0] && !ctx->dacp_discovered) {
        should_discover = true;
      }
      xSemaphoreGive(ctx->lock);
    }

    if (should_discover && ctx->dacp_queue) {
      df_dacp_msg_t msg = {DF_DACP_MSG_DISCOVER, DF_DACP_PLAYPAUSE};
      xQueueSend(ctx->dacp_queue, &msg, 0);
    }
  }

  rpos += snprintf(resp + rpos, resp_cap - (size_t)rpos, "RTSP/1.0 200 OK\r\n");

  // Apple-Challenge authentication response (RSA-2048 PKCS#1 v1.5)
  const char *challenge = df_hdr_find(hdrs, hcount, "Apple-Challenge");
  if (challenge) {
    uint8_t data[32];
    memset(data, 0, sizeof(data));
    size_t clen = df_b64_decode_unpadded(challenge, data, 22);
    if (clen > 22) clen = 22;
    memcpy(data + clen, &ctx->local_ipv4, 4);
    memcpy(data + clen + 4, ctx->mac, 6);
    size_t dlen = clen + 10;
    if (dlen < 32) dlen = 32;

    uint8_t sig[256];
    size_t sig_len = 0;
    if (df_raop_rsa_sign_challenge(data, dlen, sig, &sig_len) && sig_len > 0) {
      size_t b64_len = 0;
      if (mbedtls_base64_encode((unsigned char *)ctx->b64_scratch, sizeof(ctx->b64_scratch),
                                &b64_len, sig, sig_len) == 0) {
        while (b64_len > 0 && ctx->b64_scratch[b64_len - 1] == '=') {
          ctx->b64_scratch[--b64_len] = '\0';
        }
        rpos += snprintf(resp + rpos, resp_cap - (size_t)rpos,
                         "Apple-Response: %s\r\n", ctx->b64_scratch);
      }
    }
  }

  if (strcasecmp(method, "OPTIONS") == 0) {
    rpos += snprintf(resp + rpos, resp_cap - (size_t)rpos,
                     "Public: ANNOUNCE, SETUP, RECORD, PAUSE, FLUSH, TEARDOWN, OPTIONS, GET_PARAMETER, SET_PARAMETER\r\n");
  } else if (strcasecmp(method, "ANNOUNCE") == 0 && body) {
    const char *sdp = (const char *)body;
    ctx->has_aes_key = false;
    ctx->has_aes_iv = false;
    ctx->fmtp[0] = '\0';
    ctx->is_alac = (strcasestr(sdp, "AppleLossless") != NULL || strcasestr(sdp, "a=fmtp:") != NULL);

    if (df_extract_sdp_value(sdp, "rsaaeskey:", ctx->b64_scratch, sizeof(ctx->b64_scratch))) {
      uint8_t enc[264];
      size_t elen = df_b64_decode_unpadded(ctx->b64_scratch, enc, sizeof(enc));
      if (elen > 0 && df_raop_rsa_decrypt_aes_key(enc, elen, ctx->aes_key)) {
        ctx->has_aes_key = true;
      }
    }
    if (df_extract_sdp_value(sdp, "aesiv:", ctx->b64_scratch, sizeof(ctx->b64_scratch))) {
      uint8_t ivtmp[32];
      size_t ivlen = df_b64_decode_unpadded(ctx->b64_scratch, ivtmp, sizeof(ivtmp));
      if (ivlen >= 16) {
        memcpy(ctx->aes_iv, ivtmp, 16);
        ctx->has_aes_iv = true;
      }
    }
    df_extract_sdp_value(sdp, "a=fmtp:", ctx->fmtp, sizeof(ctx->fmtp));
    ESP_LOGI(DF_RAOP_TAG, "ANNOUNCE codec=%s crypto=%d",
             ctx->is_alac ? "ALAC" : "PCM_L16", (ctx->has_aes_key && ctx->has_aes_iv) ? 1 : 0);
  } else if (strcasecmp(method, "SETUP") == 0) {
    const char *tr = df_hdr_find(hdrs, hcount, "Transport");
    uint16_t cport = 0, tport = 0;
    if (tr) {
      const char *p = strcasestr(tr, "control_port=");
      if (p) cport = (uint16_t)atoi(p + 13);
      p = strcasestr(tr, "timing_port=");
      if (p) tport = (uint16_t)atoi(p + 12);
    }

    {
      df_rtp_session_t *old_rtp = NULL;
      if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
        old_rtp = ctx->rtp;
        ctx->rtp = NULL;
        xSemaphoreGive(ctx->lock);
      }
      if (old_rtp) df_rtp_stop(old_rtp);
    }

    uint8_t *jbuf = NULL;
    size_t jbytes = 0;
    if (ctx->event_cb) {
      df_raop_event_t evt;
      memset(&evt, 0, sizeof(evt));
      evt.type = DF_RAOP_EVT_SETUP;
      evt.codec_name = ctx->is_alac ? "ALAC" : "PCM L16";
      evt.jitter_buf_out = &jbuf;
      evt.jitter_buf_bytes_out = &jbytes;
      ok = ctx->event_cb(ctx->user_ctx, &evt);
    }

    if (ok) {
      df_rtp_session_t *new_rtp = df_rtp_start(peer,
                              (ctx->has_aes_key && ctx->has_aes_iv) ? ctx->aes_key : NULL,
                              (ctx->has_aes_key && ctx->has_aes_iv) ? ctx->aes_iv : NULL,
                              ctx->fmtp,
                              ctx->is_alac,
                              cport,
                              tport,
                              jbuf,
                              jbytes,
                              ctx->user_ctx,
                              ctx->event_cb,
                              ctx->pcm_cb);
      if (new_rtp) {
        if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
          ctx->rtp = new_rtp;
          xSemaphoreGive(ctx->lock);
        } else {
          ctx->rtp = new_rtp;
        }
        rpos += snprintf(resp + rpos, resp_cap - (size_t)rpos,
                         "Transport: RTP/AVP/UDP;unicast;mode=record;control_port=%u;timing_port=%u;server_port=%u\r\n"
                         "Session: 1\r\n",
                         new_rtp->lport_ctrl, new_rtp->lport_time, new_rtp->lport_data);
      } else {
        ok = false;
      }
    }
  } else if (strcasecmp(method, "RECORD") == 0) {
    rpos += snprintf(resp + rpos, resp_cap - (size_t)rpos, "Audio-Latency: 11025\r\n");
    if (ctx->rtp) {
      const char *ri = df_hdr_find(hdrs, hcount, "RTP-Info");
      bool has_seq = false;
      uint16_t seq = 0;
      if (ri) {
        const char *p = strcasestr(ri, "seq=");
        if (p) {
          seq = (uint16_t)atoi(p + 4);
          has_seq = true;
        }
      }
      df_rtp_flush(ctx->rtp, has_seq, seq);
    }
  } else if (strcasecmp(method, "FLUSH") == 0 || strcasecmp(method, "PAUSE") == 0) {
    if (ctx->rtp) {
      const char *ri = df_hdr_find(hdrs, hcount, "RTP-Info");
      bool has_seq = false;
      uint16_t seq = 0;
      if (ri) {
        const char *p = strcasestr(ri, "seq=");
        if (p) {
          seq = (uint16_t)atoi(p + 4);
          has_seq = true;
        }
      }
      df_rtp_flush(ctx->rtp, has_seq, seq);
    }
    if (ctx->event_cb) {
      df_raop_event_t evt;
      memset(&evt, 0, sizeof(evt));
      evt.type = DF_RAOP_EVT_PAUSE;
      ctx->event_cb(ctx->user_ctx, &evt);
    }
  } else if (strcasecmp(method, "TEARDOWN") == 0) {
    df_rtp_session_t *old_rtp = NULL;
    if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
      old_rtp = ctx->rtp;
      ctx->rtp = NULL;
      xSemaphoreGive(ctx->lock);
    } else {
      old_rtp = ctx->rtp;
      ctx->rtp = NULL;
    }
    if (old_rtp) {
      df_rtp_stop(old_rtp);
    }
    close_after = true;
  } else if (strcasecmp(method, "SET_PARAMETER") == 0 && body && content_len > 0) {
    if (ctype && strcasestr(ctype, "application/x-dmap-tagged") != NULL) {
      df_raop_event_t evt;
      memset(&evt, 0, sizeof(evt));
      evt.type = DF_RAOP_EVT_METADATA;
      if (df_dmap_parse_metadata(body, content_len, &evt.meta) && ctx->event_cb) {
        ctx->event_cb(ctx->user_ctx, &evt);
      }
    } else {
      const char *txt = (const char *)body;
      const char *vp = strcasestr(txt, "volume:");
      const char *pp = strcasestr(txt, "progress:");
      if (vp) {
        float vol_db = strtof(vp + 7, NULL);
        ctx->last_volume_db = vol_db;
        if (ctx->event_cb) {
          df_raop_event_t evt;
          memset(&evt, 0, sizeof(evt));
          evt.type = DF_RAOP_EVT_VOLUME;
          evt.volume_db = vol_db;
          ctx->event_cb(ctx->user_ctx, &evt);
        }
      } else if (pp) {
        unsigned long s = 0, c = 0, e = 0;
        if (sscanf(pp + 9, "%lu/%lu/%lu", &s, &c, &e) == 3 && e >= s && c >= s) {
          if (ctx->event_cb) {
            df_raop_event_t evt;
            memset(&evt, 0, sizeof(evt));
            evt.type = DF_RAOP_EVT_PROGRESS;
            evt.position_sec = (uint32_t)((c - s) / DF_RAOP_SAMPLE_RATE);
            evt.duration_sec = (uint32_t)((e - s) / DF_RAOP_SAMPLE_RATE);
            ctx->event_cb(ctx->user_ctx, &evt);
          }
        }
      }
    }
  } else if (strcasecmp(method, "GET_PARAMETER") == 0) {
    if (body && strcasestr((const char *)body, "volume") != NULL) {
      char vbody[48];
      int vlen = snprintf(vbody, sizeof(vbody), "volume: %.6f\r\n", ctx->last_volume_db);
      rpos += snprintf(resp + rpos, resp_cap - (size_t)rpos,
                       "Content-Type: text/parameters\r\nContent-Length: %d\r\n", vlen);
      rpos += snprintf(resp + rpos, resp_cap - (size_t)rpos,
                       "Audio-Jack-Status: connected; type=analog\r\nCSeq: %s\r\n\r\n%s",
                       cseq, vbody);
      send(sock, resp, (size_t)rpos, 0);
      if (body) free(body);
      return true;
    }
  }

  if (body) free(body);

  if (!ok) {
    int n = snprintf(resp, resp_cap,
                     "RTSP/1.0 503 Service Unavailable\r\nCSeq: %s\r\n\r\n", cseq);
    send(sock, resp, (size_t)n, 0);
    return false;
  }

  rpos += snprintf(resp + rpos, resp_cap - (size_t)rpos,
                   "Audio-Jack-Status: connected; type=analog\r\nCSeq: %s\r\n\r\n", cseq);
  if (send(sock, resp, (size_t)rpos, 0) < 0) return false;
  return !close_after;
}

static void df_raop_register_mdns(df_raop_ctx_t *ctx) {
  if (!ctx) return;
  mdns_init();
  mdns_hostname_set("deskflow");
  mdns_instance_name_set(ctx->device_name);

  if (ctx->mdns_registered) {
    mdns_service_remove("_raop", "_tcp");
    ctx->mdns_registered = false;
  }

  df_raop_format_instance_name(ctx->instance_name, sizeof(ctx->instance_name),
                               ctx->mac, ctx->device_name);

  mdns_txt_item_t txt[] = {
      {"txtvers", "1"},
      {"ch", "2"},
      {"cn", "0,1"},
      {"da", "true"},
      {"ek", "1"},
      {"et", "0,1"},
      {"md", "0,1,2"},
      {"pw", "false"},
      {"sm", "false"},
      {"sr", "44100"},
      {"ss", "16"},
      {"sv", "false"},
      {"tp", "UDP"},
      {"vn", "3"},
      {"vs", "130.14"},
      {"am", "DeskFlow"}
  };

  esp_err_t err = mdns_service_add(ctx->instance_name, "_raop", "_tcp",
                                   ctx->rtsp_port, txt, sizeof(txt) / sizeof(txt[0]));
  ctx->mdns_registered = (err == ESP_OK);
  ESP_LOGI(DF_RAOP_TAG, "mDNS _raop._tcp '%s' port=%u err=%d",
           ctx->instance_name, ctx->rtsp_port, (int)err);
}

static bool df_dacp_discover_blocking(df_raop_ctx_t *ctx) {
  char target_id[48] = {0};
  struct in_addr fallback_peer;
  memset(&fallback_peer, 0, sizeof(fallback_peer));

  if (!df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
    return false;
  }
  if (!ctx->session_active || !ctx->dacp_id[0]) {
    xSemaphoreGive(ctx->lock);
    return false;
  }
  strncpy(target_id, ctx->dacp_id, sizeof(target_id) - 1);
  fallback_peer = ctx->session_peer;
  xSemaphoreGive(ctx->lock);

  mdns_result_t *results = NULL;
  esp_err_t err = mdns_query_ptr("_dacp", "_tcp", DF_DACP_MDNS_TIMEOUT_MS, 16, &results);
  if (err != ESP_OK || results == NULL) {
    if (results) mdns_query_results_free(results);
    return false;
  }

  bool found = false;
  struct in_addr found_host = fallback_peer;
  uint16_t found_port = 0;

  for (mdns_result_t *r = results; r != NULL; r = r->next) {
    if (!r->instance_name || r->port == 0) continue;
    if (!df_raop_dacp_instance_matches(r->instance_name, target_id)) continue;

    found_port = r->port;
    found = true;
    for (mdns_ip_addr_t *a = r->addr; a != NULL; a = a->next) {
      if (a->addr.type == ESP_IPADDR_TYPE_V4 && a->addr.u_addr.ip4.addr != 0) {
        found_host.s_addr = a->addr.u_addr.ip4.addr;
        break;
      }
    }
    break;
  }
  mdns_query_results_free(results);

  if (found && found_port > 0 && found_host.s_addr != 0) {
    if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
      if (ctx->session_active && strcasecmp(ctx->dacp_id, target_id) == 0) {
        ctx->dacp_host = found_host;
        ctx->dacp_port = found_port;
        ctx->dacp_discovered = true;
      }
      xSemaphoreGive(ctx->lock);
    }
    char ip_str[20] = {0};
    inet_ntoa_r(found_host, ip_str, sizeof(ip_str));
    ESP_LOGI(DF_RAOP_TAG, "[DACP] Discovered %s at %s:%u", target_id, ip_str, (unsigned)found_port);
    return true;
  }
  return false;
}

static bool df_dacp_execute_http(struct in_addr host,
                                 uint16_t port,
                                 const char *active_remote,
                                 const char *cmd_name,
                                 int *out_errno) {
  if (out_errno) *out_errno = 0;
  char ip_str[20] = {0};
  inet_ntoa_r(host, ip_str, sizeof(ip_str));

  char req[256];
  int req_len = df_raop_format_dacp_request(req, sizeof(req), cmd_name, ip_str, port, active_remote);
  if (req_len <= 0) return false;

  int sock = socket(AF_INET, SOCK_STREAM, 0);
  if (sock < 0) {
    if (out_errno) *out_errno = errno;
    return false;
  }

  struct timeval tv;
  tv.tv_sec = 1;
  tv.tv_usec = 500000;
  setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
  setsockopt(sock, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr = host;
  addr.sin_port = htons(port);

  if (connect(sock, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
    if (out_errno) *out_errno = errno;
    close(sock);
    return false;
  }

  ssize_t sent = send(sock, req, (size_t)req_len, 0);
  if (sent != req_len) {
    if (out_errno) *out_errno = errno;
    struct linger sl = {1, 0};
    setsockopt(sock, SOL_SOCKET, SO_LINGER, &sl, sizeof(sl));
    close(sock);
    return false;
  }

  char resp_buf[128];
  memset(resp_buf, 0, sizeof(resp_buf));
  ssize_t rlen = recv(sock, resp_buf, sizeof(resp_buf) - 1, 0);
  close(sock);

  if (rlen <= 0) {
    if (out_errno) *out_errno = errno;
    return false;
  }
  int http_code = 0;
  if (sscanf(resp_buf, "HTTP/%*d.%*d %d", &http_code) == 1 &&
      (http_code >= 200 && http_code < 300)) {
    return true;
  }
  return false;
}

static void df_dacp_task(void *arg) {
  df_raop_ctx_t *ctx = (df_raop_ctx_t *)arg;
  while (ctx->running) {
    df_dacp_msg_t msg;
    if (xQueueReceive(ctx->dacp_queue, &msg, pdMS_TO_TICKS(250)) != pdTRUE) {
      continue;
    }
    if (!ctx->running) break;

    if (msg.type == DF_DACP_MSG_DISCOVER) {
      df_dacp_discover_blocking(ctx);
      continue;
    }

    const char *cmd_name = df_raop_dacp_cmd_name(msg.cmd);
    if (!cmd_name) continue;

    struct in_addr host;
    uint16_t port = 0;
    char active_remote[48] = {0};
    bool has_id = false;
    bool active = false;

    if (!df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
      continue;
    }
    active = ctx->session_active;
    has_id = (ctx->dacp_id[0] != '\0' && ctx->active_remote[0] != '\0');
    host = ctx->dacp_host;
    port = ctx->dacp_discovered ? ctx->dacp_port : 0;
    strncpy(active_remote, ctx->active_remote, sizeof(active_remote) - 1);
    if (active) ctx->dacp_cmds_sent++;
    xSemaphoreGive(ctx->lock);

    if (!active || !has_id) {
      if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
        ctx->dacp_cmds_failed++;
        xSemaphoreGive(ctx->lock);
      }
      ESP_LOGW(DF_RAOP_TAG, "[DACP] cmd=%s skipped (client did not provide DACP-ID/Active-Remote)", cmd_name);
      continue;
    }

    if (port == 0) {
      if (df_dacp_discover_blocking(ctx)) {
        if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
          host = ctx->dacp_host;
          port = ctx->dacp_discovered ? ctx->dacp_port : 0;
          xSemaphoreGive(ctx->lock);
        }
      }
    }

    bool ok = false;
    int err_no = 0;
    if (port > 0) {
      ok = df_dacp_execute_http(host, port, active_remote, cmd_name, &err_no);
      // If peer rotated ephemeral DACP port (ECONNREFUSED), re-discover once and retry.
      if (!ok && err_no == ECONNREFUSED) {
        if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
          ctx->dacp_discovered = false;
          ctx->dacp_port = 0;
          xSemaphoreGive(ctx->lock);
        }
        if (df_dacp_discover_blocking(ctx)) {
          if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
            host = ctx->dacp_host;
            port = ctx->dacp_discovered ? ctx->dacp_port : 0;
            xSemaphoreGive(ctx->lock);
          }
          if (port > 0) {
            ok = df_dacp_execute_http(host, port, active_remote, cmd_name, &err_no);
          }
        }
      }
    }

    if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
      if (ok) ctx->dacp_cmds_ok++;
      else ctx->dacp_cmds_failed++;
      xSemaphoreGive(ctx->lock);
    }
    ESP_LOGI(DF_RAOP_TAG, "[DACP] cmd=%s port=%u ok=%d err=%d", cmd_name, (unsigned)port, ok ? 1 : 0, err_no);
  }

  ctx->dacp_task = NULL;
  vTaskDelete(NULL);
}

static void df_rtsp_task(void *arg) {
  df_raop_ctx_t *ctx = (df_raop_ctx_t *)arg;
  int client_sock = -1;
  struct in_addr peer;
  memset(&peer, 0, sizeof(peer));

  while (ctx->running) {
    if (client_sock < 0) {
      fd_set rfds;
      FD_ZERO(&rfds);
      FD_SET(ctx->listen_sock, &rfds);
      struct timeval tv = {0, 200000};
      int r = select(ctx->listen_sock + 1, &rfds, NULL, NULL, &tv);
      if (r <= 0) continue;

      struct sockaddr_in paddr;
      socklen_t plen = sizeof(paddr);
      client_sock = accept(ctx->listen_sock, (struct sockaddr *)&paddr, &plen);
      if (client_sock < 0) continue;

      // Bound RTSP socket send/recv so half-open clients can never wedge df_ap_rtsp
      struct timeval sock_tv;
      sock_tv.tv_sec = 2;
      sock_tv.tv_usec = 0;
      setsockopt(client_sock, SOL_SOCKET, SO_RCVTIMEO, &sock_tv, sizeof(sock_tv));
      setsockopt(client_sock, SOL_SOCKET, SO_SNDTIMEO, &sock_tv, sizeof(sock_tv));

      peer = paddr.sin_addr;
      ctx->abort_session = false;
      ctx->last_volume_db = -12.0f;

      if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
        ctx->session_active = true;
        ctx->session_peer = peer;
        ctx->dacp_id[0] = '\0';
        ctx->active_remote[0] = '\0';
        ctx->dacp_host = peer;
        ctx->dacp_port = 0;
        ctx->dacp_discovered = false;
        xSemaphoreGive(ctx->lock);
      }

      char ip_str[20] = {0};
      inet_ntoa_r(peer, ip_str, sizeof(ip_str));
      ESP_LOGI(DF_RAOP_TAG, "RTSP client connected from %s", ip_str);
      if (ctx->event_cb) {
        df_raop_event_t evt;
        memset(&evt, 0, sizeof(evt));
        evt.type = DF_RAOP_EVT_CONNECTED;
        evt.client_ip = ip_str;
        ctx->event_cb(ctx->user_ctx, &evt);
      }
      continue;
    }

    if (ctx->abort_session) {
      goto cleanup_client;
    }

    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(client_sock, &rfds);
    // Also watch listen_sock so a new client can preempt an idle dead connection
    FD_SET(ctx->listen_sock, &rfds);
    int max_fd = (client_sock > ctx->listen_sock) ? client_sock : ctx->listen_sock;
    struct timeval tv = {0, 200000};
    int r = select(max_fd + 1, &rfds, NULL, NULL, &tv);
    if (r < 0) goto cleanup_client;
    if (r == 0) continue;

    if (FD_ISSET(client_sock, &rfds)) {
      if (!df_rtsp_handle_request(ctx, client_sock, peer)) {
        goto cleanup_client;
      }
    } else if (FD_ISSET(ctx->listen_sock, &rfds)) {
      // Only preempt if current session has no active RTP stream
      if (ctx->rtp == NULL || !ctx->rtp->playing) {
        goto cleanup_client;
      }
    }
    continue;

  cleanup_client:
    {
      df_rtp_session_t *old_rtp = NULL;
      if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
        ctx->session_active = false;
        ctx->dacp_id[0] = '\0';
        ctx->active_remote[0] = '\0';
        ctx->dacp_port = 0;
        ctx->dacp_discovered = false;
        old_rtp = ctx->rtp;
        ctx->rtp = NULL;
        xSemaphoreGive(ctx->lock);
      } else {
        old_rtp = ctx->rtp;
        ctx->rtp = NULL;
      }
      if (ctx->dacp_queue) xQueueReset(ctx->dacp_queue);
      if (old_rtp) {
        df_rtp_stop(old_rtp);
      }
    }
    if (client_sock >= 0) {
      close(client_sock);
      client_sock = -1;
    }
    if (ctx->event_cb) {
      df_raop_event_t evt;
      memset(&evt, 0, sizeof(evt));
      evt.type = DF_RAOP_EVT_STOP;
      ctx->event_cb(ctx->user_ctx, &evt);
    }
  }

  {
    df_rtp_session_t *old_rtp = NULL;
    if (df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) {
      old_rtp = ctx->rtp;
      ctx->rtp = NULL;
      xSemaphoreGive(ctx->lock);
    } else {
      old_rtp = ctx->rtp;
      ctx->rtp = NULL;
    }
    if (old_rtp) {
      df_rtp_stop(old_rtp);
    }
  }
  if (client_sock >= 0) {
    close(client_sock);
  }
  ctx->rtsp_task = NULL;
  vTaskDelete(NULL);
}

df_raop_ctx_t *df_raop_start(const df_raop_config_t *cfg) {
  if (!cfg) return NULL;
  df_raop_ctx_t *ctx = (df_raop_ctx_t *)calloc(1, sizeof(df_raop_ctx_t));
  if (!ctx) return NULL;

  strncpy(ctx->device_name,
          (cfg->device_name && cfg->device_name[0]) ? cfg->device_name : "DeskFlow",
          sizeof(ctx->device_name) - 1);
  ctx->rtsp_port = cfg->rtsp_port ? cfg->rtsp_port : DF_RAOP_DEFAULT_PORT;
  ctx->local_ipv4 = cfg->local_ipv4;
  memcpy(ctx->mac, cfg->mac, 6);
  ctx->user_ctx = cfg->user_ctx;
  ctx->event_cb = cfg->event_cb;
  ctx->pcm_cb = cfg->pcm_cb;
  ctx->listen_sock = -1;
  ctx->lock = xSemaphoreCreateMutex();
  if (!ctx->lock) {
    free(ctx);
    return NULL;
  }

  ctx->listen_sock = socket(AF_INET, SOCK_STREAM, 0);
  if (ctx->listen_sock < 0) {
    vSemaphoreDelete(ctx->lock);
    free(ctx);
    return NULL;
  }
  int reuse = 1;
  setsockopt(ctx->listen_sock, SOL_SOCKET, SO_REUSEADDR, &reuse, sizeof(reuse));

  struct sockaddr_in addr;
  memset(&addr, 0, sizeof(addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl(INADDR_ANY);
  addr.sin_port = htons(ctx->rtsp_port);
  if (bind(ctx->listen_sock, (struct sockaddr *)&addr, sizeof(addr)) < 0 ||
      listen(ctx->listen_sock, 2) < 0) {
    close(ctx->listen_sock);
    vSemaphoreDelete(ctx->lock);
    free(ctx);
    return NULL;
  }

  df_raop_register_mdns(ctx);

  ctx->dacp_queue = xQueueCreate(DF_DACP_QUEUE_LEN, sizeof(df_dacp_msg_t));
  ctx->running = true;
  if (ctx->dacp_queue) {
    xTaskCreatePinnedToCore(df_dacp_task, "df_ap_dacp", DF_DACP_STACK_BYTES,
                            ctx, 2, &ctx->dacp_task, 0);
  }
  BaseType_t ok = xTaskCreatePinnedToCore(df_rtsp_task, "df_ap_rtsp", DF_RTSP_STACK_BYTES,
                                          ctx, 3, &ctx->rtsp_task, 0);
  if (ok != pdPASS) {
    ctx->running = false;
    for (int i = 0; i < 30 && ctx->dacp_task != NULL; ++i) vTaskDelay(pdMS_TO_TICKS(15));
    if (ctx->dacp_queue) vQueueDelete(ctx->dacp_queue);
    if (ctx->mdns_registered) mdns_service_remove("_raop", "_tcp");
    close(ctx->listen_sock);
    vSemaphoreDelete(ctx->lock);
    free(ctx);
    return NULL;
  }

  return ctx;
}

void df_raop_stop(df_raop_ctx_t *ctx) {
  if (!ctx) return;
  ctx->running = false;
  ctx->abort_session = true;
  // Wait cooperatively past DF_DACP_MDNS_TIMEOUT_MS + RTSP select tick so tasks exit cleanly
  for (int i = 0; i < 150 && (ctx->rtsp_task != NULL || ctx->dacp_task != NULL); ++i) {
    vTaskDelay(pdMS_TO_TICKS(15));
  }
  if (ctx->mdns_registered) {
    mdns_service_remove("_raop", "_tcp");
    ctx->mdns_registered = false;
  }
  if (ctx->listen_sock >= 0) {
    close(ctx->listen_sock);
    ctx->listen_sock = -1;
  }
  if (ctx->rtsp_task != NULL || ctx->dacp_task != NULL) {
    ESP_LOGW(DF_RAOP_TAG, "RAOP tasks still exiting on stop; deferring ctx free to avoid UAF");
    return;
  }
  if (ctx->dacp_queue) {
    vQueueDelete(ctx->dacp_queue);
    ctx->dacp_queue = NULL;
  }
  if (ctx->lock) {
    vSemaphoreDelete(ctx->lock);
    ctx->lock = NULL;
  }
  free(ctx);
}

void df_raop_update_network(df_raop_ctx_t *ctx, uint32_t local_ipv4, const uint8_t mac[6]) {
  if (!ctx) return;
  ctx->local_ipv4 = local_ipv4;
  if (mac) memcpy(ctx->mac, mac, 6);
  df_raop_register_mdns(ctx);
}

void df_raop_disconnect_session(df_raop_ctx_t *ctx) {
  if (!ctx) return;
  ctx->abort_session = true;
}

bool df_raop_send_dacp(df_raop_ctx_t *ctx, df_raop_dacp_cmd_t cmd) {
  if (!ctx || !ctx->running || !ctx->dacp_queue || !ctx->lock) return false;
  bool can_send = false;
  if (!df_sem_take_bounded(ctx->lock, DF_LOCK_TIMEOUT_MS, &ctx->lock_timeouts)) return false;
  can_send = ctx->session_active && (ctx->dacp_id[0] != '\0') && (ctx->active_remote[0] != '\0');
  xSemaphoreGive(ctx->lock);
  if (!can_send) return false;

  df_dacp_msg_t msg = {DF_DACP_MSG_CMD, cmd};
  return xQueueSend(ctx->dacp_queue, &msg, 0) == pdTRUE;
}

bool df_raop_get_dacp_status(const df_raop_ctx_t *ctx, df_raop_dacp_status_t *out_status) {
  if (!ctx || !out_status || !ctx->lock) return false;
  memset(out_status, 0, sizeof(*out_status));
  df_raop_ctx_t *mctx = (df_raop_ctx_t *)ctx;
  if (!df_sem_take_bounded(mctx->lock, DF_LOCK_TIMEOUT_MS, &mctx->lock_timeouts)) return false;
  out_status->has_headers = (ctx->dacp_id[0] != '\0' && ctx->active_remote[0] != '\0');
  out_status->discovered = ctx->dacp_discovered;
  out_status->port = ctx->dacp_port;
  out_status->cmds_sent = ctx->dacp_cmds_sent;
  out_status->cmds_ok = ctx->dacp_cmds_ok;
  out_status->cmds_failed = ctx->dacp_cmds_failed;
  xSemaphoreGive(mctx->lock);
  return true;
}

bool df_raop_get_stats(const df_raop_ctx_t *ctx, df_raop_stats_t *out_stats) {
  if (!ctx || !out_stats || !ctx->lock) return false;
  memset(out_stats, 0, sizeof(*out_stats));
  df_raop_ctx_t *mctx = (df_raop_ctx_t *)ctx;
  if (!df_sem_take_bounded(mctx->lock, DF_LOCK_TIMEOUT_MS, &mctx->lock_timeouts)) return false;
  bool got = false;
  if (ctx->rtp) {
    *out_stats = ctx->rtp->stats;
    got = true;
  }
  xSemaphoreGive(mctx->lock);
  return got;
}

bool df_raop_get_runtime_diag(const df_raop_ctx_t *ctx, df_raop_runtime_diag_t *out_diag) {
  if (!ctx || !out_diag || !ctx->lock) return false;
  memset(out_diag, 0, sizeof(*out_diag));
  df_raop_ctx_t *mctx = (df_raop_ctx_t *)ctx;
  if (!df_sem_take_bounded(mctx->lock, DF_LOCK_TIMEOUT_MS, &mctx->lock_timeouts)) {
    out_diag->lock_timeouts = ctx->lock_timeouts;
    return false;
  }
  uint32_t to = ctx->lock_timeouts;
  if (ctx->rtsp_task != NULL) {
    out_diag->rtsp_stack_hwm_bytes = (uint32_t)uxTaskGetStackHighWaterMark(ctx->rtsp_task) * sizeof(StackType_t);
  }
  if (ctx->dacp_task != NULL) {
    out_diag->dacp_stack_hwm_bytes = (uint32_t)uxTaskGetStackHighWaterMark(ctx->dacp_task) * sizeof(StackType_t);
  }
  if (ctx->rtp != NULL) {
    to += ctx->rtp->lock_timeouts;
    if (ctx->rtp->task != NULL) {
      out_diag->rtp_stack_hwm_bytes = (uint32_t)uxTaskGetStackHighWaterMark(ctx->rtp->task) * sizeof(StackType_t);
    }
  }
  out_diag->lock_timeouts = to;
  xSemaphoreGive(mctx->lock);
  return true;
}

bool df_raop_is_mdns_registered(const df_raop_ctx_t *ctx) {
  return ctx && ctx->mdns_registered;
}

#endif  // ESP32 && DESKFLOW_ENABLE_AIRPLAY
