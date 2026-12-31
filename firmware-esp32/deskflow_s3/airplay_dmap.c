/*
 * Minimal DMAP (Digital Media Access Protocol) parser for AirPlay 1 metadata.
 * MIT License.
 */

#ifndef DESKFLOW_HOST_TEST
#include "s3_hardware_config.h"
#endif

#if (defined(DESKFLOW_ENABLE_AIRPLAY) && DESKFLOW_ENABLE_AIRPLAY) || defined(DESKFLOW_HOST_TEST)

#include "airplay_dmap.h"
#include <string.h>

static uint32_t read_be32(const uint8_t *p) {
  return ((uint32_t)p[0] << 24) |
         ((uint32_t)p[1] << 16) |
         ((uint32_t)p[2] << 8) |
         (uint32_t)p[3];
}

static bool is_dmap_container(const char tag[4]) {
  static const char *const CONTAINERS[] = {
      "mlit", "mlcl", "mdcl", "adbs", "aply", "apso", "mudl", "msrv", "mcon"
  };
  for (size_t i = 0; i < sizeof(CONTAINERS) / sizeof(CONTAINERS[0]); ++i) {
    if (memcmp(tag, CONTAINERS[i], 4) == 0) return true;
  }
  return false;
}

static void copy_dmap_str(char *dst, size_t dst_cap, const uint8_t *src, size_t src_len) {
  if (dst_cap == 0) return;
  size_t n = (src_len < (dst_cap - 1)) ? src_len : (dst_cap - 1);
  memcpy(dst, src, n);
  dst[n] = '\0';
}

static void parse_dmap_slice(const uint8_t *buf, size_t len, int depth, df_dmap_metadata_t *out) {
  if (buf == NULL || out == NULL || depth > 4) return;
  size_t off = 0;
  while (off + 8 <= len) {
    const char *tag = (const char *)(buf + off);
    uint32_t field_len = read_be32(buf + off + 4);
    off += 8;
    if (field_len > (len - off)) {
      break;
    }
    const uint8_t *payload = buf + off;
    if (is_dmap_container(tag)) {
      parse_dmap_slice(payload, field_len, depth + 1, out);
    } else if (memcmp(tag, "minm", 4) == 0) {
      copy_dmap_str(out->title, sizeof(out->title), payload, field_len);
      out->has_title = (out->title[0] != '\0');
    } else if (memcmp(tag, "asar", 4) == 0) {
      copy_dmap_str(out->artist, sizeof(out->artist), payload, field_len);
      out->has_artist = (out->artist[0] != '\0');
    } else if (memcmp(tag, "asal", 4) == 0) {
      copy_dmap_str(out->album, sizeof(out->album), payload, field_len);
      out->has_album = (out->album[0] != '\0');
    }
    off += field_len;
  }
}

bool df_dmap_parse_metadata(const uint8_t *buf, size_t len, df_dmap_metadata_t *out) {
  if (buf == NULL || out == NULL || len < 8) return false;
  memset(out, 0, sizeof(*out));
  parse_dmap_slice(buf, len, 0, out);
  return out->has_title || out->has_artist || out->has_album;
}

#endif
