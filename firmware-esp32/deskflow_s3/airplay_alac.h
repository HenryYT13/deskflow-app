/*
 * ALAC (Apple Lossless Audio Codec) decoder
 * Copyright (c) 2005 David Hammerton
 * All rights reserved.
 *
 * http://crazney.net/programs/itunes/alac.html
 *
 * Adapted for DeskFlow ESP32-S3 AirPlay 1 (RAOP) Receiver.
 *
 * Permission is hereby granted, free of charge, to any person
 * obtaining a copy of this software and associated documentation
 * files (the "Software"), to deal in the Software without
 * restriction, including without limitation the rights to use,
 * copy, modify, merge, publish, distribute, sublicense, and/or
 * sell copies of the Software, and to permit persons to whom the
 * Software is furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be
 * included in all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
 * EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
 * OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
 * NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT
 * HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY,
 * WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
 * FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR
 * OTHER DEALINGS IN THE SOFTWARE.
 */

#ifndef DESKFLOW_AIRPLAY_ALAC_H
#define DESKFLOW_AIRPLAY_ALAC_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct alac_file alac_file;

alac_file *alac_create(int samplesize, int numchannels);
void alac_decode_frame(alac_file *alac, unsigned char *inbuffer, void *outbuffer, int *outputsize);
void alac_set_info(alac_file *alac, char *inputbuffer);
void alac_allocate_buffers(alac_file *alac);
void alac_free(alac_file *alac);

/**
 * Convenience helper to create and configure an ALAC decoder directly from
 * the 12-integer AirPlay SDP a=fmtp line:
 *   fmtp = [payloadType, frameSize, 7a, sampleSize, riceHistMult,
 *           riceInitHist, riceKMod, channels, 80, 82, 86, sampleRate]
 */
alac_file *df_alac_create_from_fmtp(const int fmtp[12]);

struct alac_file {
  unsigned char *input_buffer;
  int input_buffer_bitaccumulator;

  int samplesize;
  int numchannels;
  int bytespersample;

  int32_t *predicterror_buffer_a;
  int32_t *predicterror_buffer_b;

  int32_t *outputsamples_buffer_a;
  int32_t *outputsamples_buffer_b;

  int32_t *uncompressed_bytes_buffer_a;
  int32_t *uncompressed_bytes_buffer_b;

  uint32_t setinfo_max_samples_per_frame;
  uint8_t setinfo_7a;
  uint8_t setinfo_sample_size;
  uint8_t setinfo_rice_historymult;
  uint8_t setinfo_rice_initialhistory;
  uint8_t setinfo_rice_kmodifier;
  uint8_t setinfo_7f;
  uint16_t setinfo_80;
  uint32_t setinfo_82;
  uint32_t setinfo_86;
  uint32_t setinfo_8a_rate;
};

#ifdef __cplusplus
}
#endif

#endif  // DESKFLOW_AIRPLAY_ALAC_H
