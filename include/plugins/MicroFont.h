#pragma once

#include <Arduino.h>

// A compact 3x5 uppercase font for the now-playing ticker on the 16x16
// matrix. Roughly half the height of the 5x7 system font, so the track
// name reads on the panel instead of filling it. Each glyph is 5 rows of
// 3 bits (bit2 = left column, bit0 = right column). Advance is 4px (3 wide
// + 1 gap). music_text is uppercased in HA, so only A-Z, 0-9, space and a
// little punctuation are covered; anything else renders as a blank.

static const uint8_t MICRO_W = 3;
static const uint8_t MICRO_H = 5;
static const uint8_t MICRO_ADV = 4;

static const uint8_t MICRO_AZ[26][5] = {
    {2, 5, 7, 5, 5}, // A
    {6, 5, 6, 5, 6}, // B
    {3, 4, 4, 4, 3}, // C
    {6, 5, 5, 5, 6}, // D
    {7, 4, 6, 4, 7}, // E
    {7, 4, 6, 4, 4}, // F
    {3, 4, 5, 5, 3}, // G
    {5, 5, 7, 5, 5}, // H
    {7, 2, 2, 2, 7}, // I
    {1, 1, 1, 5, 2}, // J
    {5, 5, 6, 5, 5}, // K
    {4, 4, 4, 4, 7}, // L
    {5, 7, 7, 5, 5}, // M
    {5, 6, 5, 5, 5}, // N
    {2, 5, 5, 5, 2}, // O
    {6, 5, 6, 4, 4}, // P
    {2, 5, 5, 2, 1}, // Q
    {6, 5, 6, 5, 5}, // R
    {3, 4, 2, 1, 6}, // S
    {7, 2, 2, 2, 2}, // T
    {5, 5, 5, 5, 2}, // U
    {5, 5, 5, 2, 2}, // V
    {5, 5, 7, 7, 5}, // W
    {5, 5, 2, 5, 5}, // X
    {5, 5, 2, 2, 2}, // Y
    {7, 1, 2, 4, 7}, // Z
};

static const uint8_t MICRO_09[10][5] = {
    {2, 5, 5, 5, 2}, // 0
    {2, 6, 2, 2, 7}, // 1
    {6, 1, 2, 4, 7}, // 2
    {6, 1, 2, 1, 6}, // 3
    {5, 5, 7, 1, 1}, // 4
    {7, 4, 6, 1, 6}, // 5
    {3, 4, 6, 5, 2}, // 6
    {7, 1, 2, 2, 2}, // 7
    {2, 5, 2, 5, 2}, // 8
    {2, 5, 3, 1, 6}, // 9
};

// Fill out[5] with the glyph for c. Returns false (and leaves a blank) for
// characters with no glyph, so unknown input just shows as a gap.
static inline bool microGlyph(char c, uint8_t out[5])
{
  for (int i = 0; i < 5; i++)
    out[i] = 0;
  if (c >= 'A' && c <= 'Z')
  {
    for (int i = 0; i < 5; i++)
      out[i] = MICRO_AZ[c - 'A'][i];
    return true;
  }
  if (c >= '0' && c <= '9')
  {
    for (int i = 0; i < 5; i++)
      out[i] = MICRO_09[c - '0'][i];
    return true;
  }
  switch (c)
  {
  case '-':
    out[2] = 7;
    return true;
  case '.':
    out[4] = 2;
    return true;
  case '\'':
    out[0] = 2;
    out[1] = 2;
    return true;
  case ',':
    out[3] = 2;
    out[4] = 4;
    return true;
  case '!':
    out[0] = 2;
    out[1] = 2;
    out[2] = 2;
    out[4] = 2;
    return true;
  case '?':
    out[0] = 6;
    out[1] = 1;
    out[2] = 2;
    out[4] = 2;
    return true;
  case '/':
    out[0] = 1;
    out[1] = 1;
    out[2] = 2;
    out[3] = 4;
    out[4] = 4;
    return true;
  case '&':
  case '(':
  case ')':
  case ':':
    // treated as a space-width blank
    return true;
  default:
    return false; // space and anything unknown: blank
  }
}
