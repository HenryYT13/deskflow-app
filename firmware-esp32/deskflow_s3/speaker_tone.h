#ifndef DESKFLOW_S3_SPEAKER_TONE_H
#define DESKFLOW_S3_SPEAKER_TONE_H

#include <stddef.h>
#include <stdint.h>
#include <math.h>

class SpeakerTone {
 public:
  static constexpr uint32_t maxDurationMs = 3000;

  bool begin(uint32_t sampleRate, uint32_t frequency, uint32_t durationMs) {
    if (sampleRate < 8000 || sampleRate > 48000 || frequency == 0 ||
        frequency >= sampleRate / 2 || durationMs == 0 || durationMs > maxDurationMs) return false;
    _phaseStep = static_cast<uint32_t>((uint64_t(frequency) << 32) / sampleRate);
    _phase = 0;
    _total = sampleRate * durationMs / 1000;
    _position = 0;
    _fade = sampleRate / 200; // 5 ms at each edge.
    return true;
  }

  // The caller supplies at most the ring's free space, then enqueues the
  // complete returned block on the same loop iteration.
  size_t read(int16_t* output, size_t capacity) {
    if (!output) return 0;
    size_t count = 0;
    while (count < capacity && !finished()) {
      uint32_t edge = _total - 1 - _position;
      if (edge > _position) edge = _position;
      const float envelope = edge < _fade ? float(edge) / _fade : 1.0f;
      const float angle = float(_phase) * (6.28318530718f / 4294967296.0f);
      output[count++] = static_cast<int16_t>(sinf(angle) * (8192.0f * envelope));
      _phase += _phaseStep;
      ++_position;
    }
    return count;
  }

  bool finished() const { return _position == _total; }

 private:
  uint32_t _phase = 0;
  uint32_t _phaseStep = 0;
  uint32_t _total = 0;
  uint32_t _position = 0;
  uint32_t _fade = 0;
};

#endif
