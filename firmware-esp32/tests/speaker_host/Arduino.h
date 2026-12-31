#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>

#ifndef PROGMEM
#define PROGMEM
#endif

#ifndef pgm_read_byte
#define pgm_read_byte(addr) (*(const uint8_t*)(addr))
#endif

using String = std::string;
using std::min;

unsigned long millis();
