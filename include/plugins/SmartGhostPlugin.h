#pragma once

#include "PluginManager.h"
#include "ghost_context.h"
#include <time.h>

// Smart Ghost: Casper as a little resident. Keeps his mini-ghost mood engine
// (drift, wander, peek, upside-down, fade) and adds an info layer (time and
// outdoor temperature, alternating) plus household awareness driven by the
// Aqara alarm state pushed from Home Assistant:
//   HOME   -> normal antics + info layer
//   ASLEEP -> settles, closes eyes, floating Zs, dimmed  (armed_night)
//   AWAY   -> waves goodbye, fades out, screen rests      (armed_away)
// State changes play one-shot transitions (arrive / leave / sleep / wake).
class SmartGhostPlugin : public Plugin
{
private:
  enum Mood
  {
    DRIFT,
    WANDER,
    FADE_OUT,
    GONE,
    FADE_IN,
    PEEK,
    UPSIDE_DOWN
  };

  enum Scene
  {
    ACTIVE,         // home, awake: mood engine + info layer
    WEATHER_REACT,  // brief weather reaction, then back to ACTIVE
    GOING_TO_SLEEP, // one-shot settle + close eyes
    SLEEPING,       // at rest, eyes closed, Zs, dim
    WAKING,         // one-shot open eyes + stretch
    LEAVING,        // one-shot goodbye wave + fade out
    AWAY,           // nobody home: screen rests
    ARRIVING,       // one-shot slide in + greeting
    FOCUS,          // in a meeting: calm, centred, non-distracting
    HEADSUP,        // one-shot alert that a meeting is about to start
    DANCE           // music playing: bob and sway to the beat
  };

  enum WeatherAnim
  {
    W_NONE,
    W_UMBRELLA, // rain: shelters under a little umbrella
    W_STARTLE,  // thunder: wide eyes + a bolt + a flash
    W_SWEAT,    // hot: a sweat drop and a fan-bob
    W_SHIVER,   // cool: a little jitter
    W_HAPPY     // sunny: an energetic bounce
  };

  static const uint16_t TICK_MS = 220;
  static const uint8_t GHOST_Y = 6;
  static const int8_t X_MIN = 0;
  static const int8_t X_MAX = 6;
  static const int8_t HOME_X = 3;
  static const uint8_t INFO_BRIGHT = 140;
  static const uint8_t NIGHT_BRIGHT = 90;
  static const uint32_t INFO_SWAP_TICKS = 136; // ~30s at 220ms/tick
  static const int16_t REACT_LEN = 22;         // ~5s weather reaction
  static const int16_t REACT_COOLDOWN = 230;   // ~50s between reactions
  static const int HOT_C = 32;                  // sweat at/above this
  static const int COOL_C = 23;                 // shiver at/below this

  // one-shot scene lengths (ticks)
  static const int16_t SLEEP_IN_TICKS = 7;
  static const int16_t WAKE_TICKS = 8;
  static const int16_t LEAVE_TICKS = 10;

  // context
  HomeState lastHome = HomeState::UNKNOWN;
  bool lastMeetingSoon = false;

  // scene state
  Scene scene = ACTIVE;
  int16_t sceneTicks = 0;

  // mood (within ACTIVE)
  Mood mood = DRIFT;
  int8_t ghostX = HOME_X;
  int8_t direction = 1;
  int16_t moodTicks = 20;
  uint8_t fade = 255;
  uint8_t blinkTicks = 0;
  bool flipped = false;
  bool peekHolding = false;

  // info layer
  bool showTemp = false;
  uint32_t infoTicks = 0;

  // sleep
  uint8_t zPhase = 0;
  int8_t hop = 0;

  // weather reaction
  WeatherAnim weatherAnim = W_NONE;
  int16_t reactCooldown = REACT_COOLDOWN;
  int8_t jitter = 0;

  // time
  struct tm timeinfo;
  bool haveTime = false;

  uint32_t tickCount = 0;
  unsigned long nextTick = 0;
  uint8_t frame[256];

  // now-playing ticker (track name scrolls once across the top on change)
  char tickerText[64] = {0};
  char lastSeen[64] = {0};
  uint16_t musicScroll = 0;
  bool tickerActive = false;

  HomeState effectiveHome();
  void put(int x, int y, uint8_t value);
  void pickNextMood();
  void stepMood();
  void step();
  void drawDigit(int x, int y, int d, uint8_t bright);
  void drawInfo();
  void drawGhost(int8_t gx, uint8_t bright, bool eyesClosed);
  void drawZs(uint8_t bright);
  WeatherAnim pickWeatherAnim();
  void drawWeather();
  void drawExclaim(int x, int y, uint8_t bright);
  void drawNote(int x, int y, uint8_t bright);
  void drawMicroText(const char *text, int scroll, int y, uint8_t bright);
  void render();

public:
  void setup() override;
  void loop() override;
  const char *getName() const override;
};
