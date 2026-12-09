#pragma once

#include <Arduino.h>

// A very compact 3x4 uppercase font for the now-playing ticker on the 16x16
// matrix. Four rows tall (shorter again at Amon's request) so the track name
// sits low on the panel and leaves plenty of room for the ghost. Each glyph
// is 4 rows of 3 bits (bit2 = left column, bit0 = right column). Advance is
// 4px (3 wide + 1 gap). music_text is uppercased in HA, so only A-Z, 0-9,
// space and a little punctuation are covered; anything else renders blank.

static const uint8_t MICRO_W = 3;
static const uint8_t MICRO_H = 4;
static const uint8_t MICRO_ADV = 4;

static const uint8_t MICRO_AZ[26][4] = {
    {2, 5, 7, 5}, // A
    {6, 6, 5, 6}, // B
    {3, 4, 4, 3}, // C
    {6, 5, 5, 6}, // D
    {7, 6, 4, 7}, // E
    {7, 6, 4, 4}, // F
    {3, 4, 5, 3}, // G
    {5, 7, 5, 5}, // H
    {7, 2, 2, 7}, // I
    {1, 1, 5, 2}, // J
    {5, 6, 6, 5}, // K
    {4, 4, 4, 7}, // L
    {5, 7, 7, 5}, // M
    {5, 6, 5, 5}, // N
    {2, 5, 5, 2}, // O
    {6, 5, 6, 4}, // P
    {2, 5, 5, 3}, // Q
    {6, 5, 6, 5}, // R
    {3, 6, 1, 6}, // S
    {7, 2, 2, 2}, // T
    {5, 5, 5, 2}, // U
    {5, 5, 2, 2}, // V
    {5, 5, 7, 5}, // W
    {5, 2, 2, 5}, // X
    {5, 2, 2, 2}, // Y
    {7, 1, 4, 7}, // Z
};

static const uint8_t MICRO_09[10][4] = {
    {2, 5, 5, 2}, // 0
    {2, 6, 2, 7}, // 1
    {6, 1, 2, 7}, // 2
    {7, 3, 1, 7}, // 3
    {5, 7, 1, 1}, // 4
    {7, 6, 1, 6}, // 5
    {3, 6, 5, 2}, // 6
    {7, 1, 2, 2}, // 7
    {2, 7, 5, 2}, // 8
    {2, 5, 3, 6}, // 9
};

// Fill out[4] with the glyph for c. Returns false (and leaves a blank) for
// characters with no glyph, so unknown input just shows as a gap.
static inline bool microGlyph(char c, uint8_t out[4])
{
  for (int i = 0; i < 4; i++)
    out[i] = 0;
  if (c >= 'A' && c <= 'Z')
  {
    for (int i = 0; i < 4; i++)
      out[i] = MICRO_AZ[c - 'A'][i];
    return true;
  }
  if (c >= '0' && c <= '9')
  {
    for (int i = 0; i < 4; i++)
      out[i] = MICRO_09[c - '0'][i];
    return true;
  }
  switch (c)
  {
  case '-':
    out[1] = 7;
    return true;
  case '.':
    out[3] = 2;
    return true;
  case '\'':
    out[0] = 2;
    out[1] = 2;
    return true;
  case ',':
    out[2] = 2;
    out[3] = 4;
    return true;
  case '!':
    out[0] = 2;
    out[1] = 2;
    out[3] = 2;
    return true;
  case '?':
    out[0] = 6;
    out[1] = 3;
    out[3] = 2;
    return true;
  case '/':
    out[0] = 1;
    out[1] = 2;
    out[2] = 2;
    out[3] = 4;
    return true;
  case '&':
  case '(':
  case ')':
  case ':':
    return true; // space-width blank
  default:
    return false; // space and anything unknown: blank
  }
}
