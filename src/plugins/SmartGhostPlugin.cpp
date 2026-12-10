#include "plugins/SmartGhostPlugin.h"
#include "plugins/GhostSprites.h"
#include "plugins/MicroFont.h"
#include <string.h>

void SmartGhostPlugin::setup()
{
  scene = ACTIVE;
  mood = DRIFT;
  ghostX = HOME_X;
  direction = 1;
  moodTicks = 20;
  fade = 255;
  blinkTicks = 0;
  flipped = false;
  peekHolding = false;
  showTemp = false;
  infoTicks = 0;
  zPhase = 0;
  hop = 0;
  weatherAnim = W_NONE;
  reactCooldown = REACT_COOLDOWN;
  jitter = 0;
  sceneTicks = 0;
  tickCount = 0;
  nextTick = 0;
  haveTime = false;
  lastMeetingSoon = GhostContext.meetingSoon;
  lastHome = effectiveHome();
  // start already in the right resting scene for the current household state
  if (lastHome == HomeState::ASLEEP)
  {
    scene = SLEEPING;
  }
  else if (lastHome == HomeState::AWAY)
  {
    scene = AWAY;
  }
  tickerText[0] = '\0';
  lastSeen[0] = '\0';
  musicScroll = 0;
  tickerActive = false;
  render();
}

HomeState SmartGhostPlugin::effectiveHome()
{
  // Default to HOME when we have never heard from Home Assistant, so the mode
  // is useful on its own; a real state always overrides this.
  if (GhostContext.home == HomeState::UNKNOWN)
  {
    return HomeState::HOME;
  }
  return GhostContext.home;
}

void SmartGhostPlugin::loop()
{
  if (millis() < nextTick)
  {
    return;
  }
  nextTick = millis() + TICK_MS;

  time_t now = time(nullptr);
  haveTime = now > 1600000000;
  if (haveTime)
  {
    localtime_r(&now, &timeinfo);
  }

  HomeState home = effectiveHome();
  if (home != lastHome)
  {
    if (home == HomeState::ASLEEP)
    {
      scene = GOING_TO_SLEEP;
      sceneTicks = 0;
    }
    else if (home == HomeState::AWAY)
    {
      scene = LEAVING;
      sceneTicks = 0;
      flipped = false;
    }
    else // HOME
    {
      if (lastHome == HomeState::AWAY)
      {
        scene = ARRIVING;
        sceneTicks = 0;
        ghostX = -((int8_t)GHOST_MINI_W);
        fade = 255;
        flipped = false;
      }
      else if (lastHome == HomeState::ASLEEP)
      {
        scene = WAKING;
        sceneTicks = 0;
        fade = 255;
        hop = 0;
      }
      else
      {
        scene = ACTIVE;
        fade = 255;
      }
    }
    lastHome = home;
  }

  // household behaviour while home and awake (sleep/away/transitions win).
  // priority: meeting (busy) > music > normal. The one-shots HEADSUP and
  // WEATHER_REACT run to completion before we re-evaluate.
  if (home == HomeState::HOME &&
      (scene == ACTIVE || scene == FOCUS || scene == DANCE ||
       scene == WEATHER_REACT || scene == HEADSUP))
  {
    if (scene != HEADSUP && scene != WEATHER_REACT)
    {
      Scene desired = GhostContext.busy ? FOCUS
                      : (GhostContext.musicPlaying ? DANCE : ACTIVE);
      if (scene != desired)
      {
        scene = desired;
        sceneTicks = 0;
        ghostX = HOME_X;
        hop = 0;
        if (desired == ACTIVE)
        {
          mood = DRIFT;
          moodTicks = 18;
          fade = 255;
        }
        if (desired == DANCE)
        {
          // re-scroll the current track name when the dance (re)starts
          lastSeen[0] = '\0';
        }
      }
    }
    // heads-up one-shot before a meeting (not while already in one)
    if (GhostContext.meetingSoon && !lastMeetingSoon && !GhostContext.busy &&
        scene != HEADSUP && scene != WEATHER_REACT && scene != FOCUS)
    {
      scene = HEADSUP;
      sceneTicks = 0;
      ghostX = HOME_X;
      hop = 0;
    }
  }
  lastMeetingSoon = GhostContext.meetingSoon;

  step();
  render();
}

void SmartGhostPlugin::pickNextMood()
{
  int p = GhostContext.personality; // 0 calm .. 3 chaotic
  // calmer personalities stay in gentle drift more often and for longer
  static const int driftOnly[4] = {60, 25, 10, 0};
  static const int driftLen[4] = {40, 20, 14, 8};

  if (random(100) < driftOnly[p])
  {
    mood = DRIFT;
    moodTicks = driftLen[p];
    return;
  }

  long r = random(100);
  if (r < 25)
  {
    mood = WANDER;
  }
  else if (r < 45)
  {
    mood = FADE_OUT;
  }
  else if (r < 62)
  {
    mood = PEEK;
    ghostX = -((int8_t)GHOST_MINI_W);
    peekHolding = false;
    moodTicks = 0;
    fade = 255;
  }
  else if (r < 82)
  {
    mood = UPSIDE_DOWN;
    flipped = true;
    moodTicks = 24;
  }
  else
  {
    mood = DRIFT;
    moodTicks = driftLen[p];
  }
}

void SmartGhostPlugin::stepMood()
{
  switch (mood)
  {
  case DRIFT:
  case UPSIDE_DOWN:
    if (tickCount % 2 == 0)
    {
      ghostX += direction;
      if (ghostX >= X_MAX || ghostX <= X_MIN)
      {
        direction = -direction;
      }
    }
    if (--moodTicks <= 0)
    {
      if (mood == UPSIDE_DOWN)
      {
        flipped = false;
        mood = DRIFT;
        moodTicks = 16;
      }
      else
      {
        pickNextMood();
      }
    }
    break;

  case WANDER:
    if (tickCount % 2 == 0)
    {
      ghostX += direction;
      if (ghostX > 15)
      {
        ghostX = -((int8_t)GHOST_MINI_W);
      }
      else if (ghostX < -((int8_t)GHOST_MINI_W))
      {
        ghostX = 15;
      }
      if (ghostX >= X_MIN && ghostX <= X_MAX && random(100) < 6)
      {
        mood = DRIFT;
        moodTicks = 18;
      }
    }
    break;

  case FADE_OUT:
    if (fade <= 50)
    {
      fade = 0;
      mood = GONE;
      moodTicks = 12;
    }
    else
    {
      fade -= 50;
    }
    break;

  case GONE:
    if (--moodTicks <= 0)
    {
      ghostX = random(X_MIN, X_MAX + 1);
      mood = FADE_IN;
    }
    break;

  case FADE_IN:
    if (fade >= 205)
    {
      fade = 255;
      mood = DRIFT;
      moodTicks = 18;
    }
    else
    {
      fade += 50;
    }
    break;

  case PEEK:
    if (!peekHolding)
    {
      if (ghostX < -5)
      {
        ghostX++;
      }
      else
      {
        peekHolding = true;
        moodTicks = 10;
      }
    }
    else if (moodTicks > 0)
    {
      moodTicks--;
    }
    else
    {
      ghostX--;
      if (ghostX <= -((int8_t)GHOST_MINI_W))
      {
        ghostX = random(X_MIN, X_MAX + 1);
        fade = 0;
        mood = FADE_IN;
      }
    }
    break;
  }
}

void SmartGhostPlugin::step()
{
  tickCount++;

  // blinking is shared by the awake scenes
  if (blinkTicks > 0)
  {
    blinkTicks--;
  }
  else if (random(100) < 4)
  {
    blinkTicks = 1;
  }

  switch (scene)
  {
  case ACTIVE:
    stepMood();
    if (++infoTicks >= INFO_SWAP_TICKS)
    {
      infoTicks = 0;
      showTemp = !showTemp;
    }
    // every so often, if the weather warrants it, play a brief reaction
    if (reactCooldown > 0)
    {
      reactCooldown--;
    }
    else
    {
      WeatherAnim a = pickWeatherAnim();
      reactCooldown = REACT_COOLDOWN;
      if (a != W_NONE)
      {
        weatherAnim = a;
        scene = WEATHER_REACT;
        sceneTicks = 0;
        jitter = 0;
        hop = 0;
        ghostX = HOME_X;
      }
    }
    break;

  case WEATHER_REACT:
    if (weatherAnim == W_SHIVER)
    {
      jitter = (tickCount % 2 == 0) ? 1 : -1;
    }
    else if (weatherAnim == W_SWEAT || weatherAnim == W_HAPPY)
    {
      hop = (tickCount % 2 == 0) ? -1 : 0;
    }
    if (++sceneTicks >= REACT_LEN)
    {
      hop = 0;
      jitter = 0;
      scene = ACTIVE;
    }
    break;

  case GOING_TO_SLEEP:
    // drift toward the middle and settle
    if (ghostX < HOME_X)
      ghostX++;
    else if (ghostX > HOME_X)
      ghostX--;
    if (++sceneTicks >= SLEEP_IN_TICKS)
    {
      scene = SLEEPING;
      ghostX = HOME_X;
      zPhase = 0;
    }
    break;

  case SLEEPING:
    zPhase = (zPhase + 1) % 12;
    // gentle breathing bob every so often
    if (tickCount % 8 == 0)
    {
      hop = (hop == 0) ? -1 : 0;
    }
    break;

  case WAKING:
    if (sceneTicks == 0)
    {
      hop = -1; // a little stretch up
    }
    if (++sceneTicks >= WAKE_TICKS)
    {
      hop = 0;
      scene = ACTIVE;
      mood = DRIFT;
      moodTicks = 18;
      ghostX = HOME_X;
      fade = 255;
      infoTicks = 0;
      showTemp = false;
    }
    break;

  case LEAVING:
    // a quick wave (bob) for the first few ticks, then fade out
    if (sceneTicks < 4)
    {
      hop = (sceneTicks % 2 == 0) ? -1 : 0;
    }
    else
    {
      hop = 0;
      if (fade > 40)
        fade -= 40;
      else
        fade = 0;
    }
    if (++sceneTicks >= LEAVE_TICKS || fade == 0)
    {
      scene = AWAY;
    }
    break;

  case AWAY:
    // screen rests; nothing to animate
    break;

  case ARRIVING:
    // slide in from the left edge to home, then settle
    if (ghostX < HOME_X)
    {
      ghostX++;
    }
    else
    {
      hop = (sceneTicks % 2 == 0) ? -1 : 0; // happy little bounce
      if (++sceneTicks >= 6)
      {
        hop = 0;
        scene = ACTIVE;
        mood = DRIFT;
        moodTicks = 18;
        infoTicks = 0;
        showTemp = false;
      }
    }
    break;

  case FOCUS:
    // sit calm and slightly raised so the progress bar owns the bottom row
    hop = -1;
    break;

  case HEADSUP:
    hop = (tickCount % 2 == 0) ? -1 : 0;
    if (++sceneTicks >= REACT_LEN)
    {
      hop = 0;
      scene = ACTIVE;
    }
    break;

  case DANCE:
  {
    // barely-there groove: mostly still, a single 1px lean each way and a
    // slow bob, so he reads as "enjoying it" rather than dancing hard
    static const int8_t sway[16] = {0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, -1, 0, 0, 0};
    ghostX = HOME_X + sway[tickCount % 16];
    hop = (tickCount % 8 == 0) ? -1 : 0;

    // start the name scrolling once whenever the track changes
    if (strncmp(lastSeen, GhostContext.musicText, sizeof(lastSeen)) != 0)
    {
      strncpy(lastSeen, GhostContext.musicText, sizeof(lastSeen) - 1);
      lastSeen[sizeof(lastSeen) - 1] = '\0';
      strncpy(tickerText, lastSeen, sizeof(tickerText) - 1);
      tickerText[sizeof(tickerText) - 1] = '\0';
      musicScroll = 0;
      tickerActive = (tickerText[0] != '\0');
    }
    if (tickerActive)
    {
      musicScroll++;
      int textW = (int)strlen(tickerText) * MICRO_ADV;
      if ((int)musicScroll > textW + 16)
        tickerActive = false;
    }
    break;
  }
  }
}

void SmartGhostPlugin::put(int x, int y, uint8_t value)
{
  if (x < 0 || x > 15 || y < 0 || y > 15)
  {
    return;
  }
  uint8_t &px = frame[y * 16 + x];
  if (value > px)
  {
    px = value;
  }
}

void SmartGhostPlugin::drawDigit(int x, int y, int d, uint8_t bright)
{
  if (d < 0 || d > 9)
  {
    return;
  }
  for (int yy = 0; yy < 5; yy++)
  {
    for (int xx = 0; xx < 3; xx++)
    {
      if (GHOST_DIGITS[d][yy] & (0b100 >> xx))
      {
        put(x + xx, y + yy, bright);
      }
    }
  }
}

void SmartGhostPlugin::drawInfo()
{
  if (showTemp && GhostContext.haveTemp)
  {
    int t = GhostContext.tempC;
    if (t < -99)
      t = -99;
    if (t > 99)
      t = 99;
    bool neg = t < 0;
    if (neg)
    {
      t = -t;
    }
    int x = 4;
    if (neg)
    {
      put(x, 2, INFO_BRIGHT);
      put(x + 1, 2, INFO_BRIGHT);
      x = 2;
    }
    if (t >= 10)
    {
      drawDigit(x, 0, (t / 10) % 10, INFO_BRIGHT);
      x += 4;
    }
    drawDigit(x, 0, t % 10, INFO_BRIGHT);
    x += 4;
    // small degree mark, top-right of the number
    put(x, 0, INFO_BRIGHT);
    put(x + 1, 0, INFO_BRIGHT);
    put(x, 1, INFO_BRIGHT);
    put(x + 1, 1, INFO_BRIGHT);
  }
  else if (haveTime)
  {
    int digits[4] = {timeinfo.tm_hour / 10, timeinfo.tm_hour % 10,
                     timeinfo.tm_min / 10, timeinfo.tm_min % 10};
    for (int i = 0; i < 4; i++)
    {
      drawDigit(i * 4, 0, digits[i], INFO_BRIGHT);
    }
  }
  else
  {
    // dashes until time syncs
    for (int i = 0; i < 4; i++)
    {
      for (int x = 0; x < 3; x++)
      {
        put(i * 4 + x, 2, INFO_BRIGHT);
      }
    }
  }
}

void SmartGhostPlugin::drawGhost(int8_t gx, uint8_t bright, bool eyesClosed)
{
  for (int row = 0; row < GHOST_MINI_H; row++)
  {
    int srcRow = flipped ? (GHOST_MINI_H - 1 - row) : row;
    uint16_t bits = GHOST_MINI[srcRow];
    bool blink = eyesClosed || (blinkTicks > 0);
    if (blink && srcRow == GHOST_MINI_EYE_ROW)
    {
      bits &= ~GHOST_MINI_EYE_MASK;
    }
    for (int col = 0; col < GHOST_MINI_W; col++)
    {
      if (bits & (0x8000 >> col))
      {
        put(gx + col, GHOST_Y + row + hop, bright);
      }
    }
  }
}

void SmartGhostPlugin::drawZs(uint8_t bright)
{
  // three little z marks drifting up and to the right of his head
  static const uint8_t Z[3] = {0b111, 0b010, 0b111};
  int baseX = ghostX + GHOST_MINI_W - 2;
  int baseY = GHOST_Y - 2;
  for (int i = 0; i < 3; i++)
  {
    int phase = (zPhase + i * 4) % 12;
    int zy = baseY - phase;
    int zx = baseX + i + phase / 4;
    uint8_t b = (phase < 9) ? bright : (bright / 3);
    for (int ry = 0; ry < 3; ry++)
    {
      for (int rx = 0; rx < 3; rx++)
      {
        if (Z[ry] & (0b100 >> rx))
        {
          put(zx + rx, zy + ry, b);
        }
      }
    }
  }
}

SmartGhostPlugin::WeatherAnim SmartGhostPlugin::pickWeatherAnim()
{
  // temperature first (Singapore: hot is the usual one)
  if (GhostContext.haveTemp && GhostContext.tempC >= HOT_C)
  {
    return W_SWEAT;
  }
  if (GhostContext.haveTemp && GhostContext.tempC <= COOL_C)
  {
    return W_SHIVER;
  }
  switch (GhostContext.weather)
  {
  case WeatherKind::HEAVY_RAIN:
  case WeatherKind::RAIN:
    return W_UMBRELLA;
  case WeatherKind::THUNDER:
    return W_STARTLE;
  case WeatherKind::SUNNY:
    return W_HAPPY;
  default:
    return W_NONE;
  }
}

void SmartGhostPlugin::drawWeather()
{
  int gx = ghostX + jitter;

  switch (weatherAnim)
  {
  case W_UMBRELLA:
  {
    int cx = gx + 4;
    int topY = GHOST_Y - 4;
    for (int x = -3; x <= 3; x++)
    {
      put(cx + x, topY + 1, 200);
    }
    for (int x = -2; x <= 2; x++)
    {
      put(cx + x, topY, 200);
    }
    for (int y = topY + 2; y < GHOST_Y; y++)
    {
      put(cx, y, 160);
    }
    int p = tickCount % 4;
    put(gx - 1, GHOST_Y + 1 + p, 120);
    put(gx + GHOST_MINI_W, GHOST_Y + 3 + ((p + 2) % 4), 120);
    drawGhost(gx, 255, false);
    break;
  }
  case W_STARTLE:
  {
    if (tickCount % 4 < 1)
    {
      for (int i = 0; i < 256; i++)
      {
        if (frame[i] < 40)
        {
          frame[i] = 40;
        }
      }
    }
    int bx = gx + GHOST_MINI_W;
    int by = GHOST_Y - 3;
    put(bx + 1, by, 255);
    put(bx, by + 1, 255);
    put(bx + 1, by + 1, 255);
    put(bx, by + 2, 255);
    put(bx + 2, by + 2, 255);
    put(bx + 1, by + 3, 255);
    drawGhost(gx, 255, false);
    break;
  }
  case W_SWEAT:
  {
    drawGhost(gx, 255, false);
    int dy = GHOST_Y + (tickCount % 5);
    put(gx + GHOST_MINI_W - 1, dy, 200);
    break;
  }
  default:
    drawGhost(gx, 255, false);
    break;
  }
}

void SmartGhostPlugin::drawExclaim(int x, int y, uint8_t bright)
{
  put(x, y, bright);
  put(x, y + 1, bright);
  put(x, y + 2, bright);
  put(x, y + 4, bright);
}

void SmartGhostPlugin::drawNote(int x, int y, uint8_t bright)
{
  put(x, y + 2, bright); // note head
  put(x + 1, y + 2, bright);
  put(x + 1, y, bright); // stem
  put(x + 1, y + 1, bright);
  put(x + 2, y, bright); // flag
}

// Scroll `text` leftward across the top in the 3x5 micro font. `scroll` is
// how far it has travelled in pixels; only glyphs on screen are drawn.
void SmartGhostPlugin::drawMicroText(const char *text, int scroll, int y, uint8_t bright)
{
  int len = (int)strlen(text);
  for (int i = 0; i < len; i++)
  {
    int cx = 16 + i * MICRO_ADV - scroll;
    if (cx <= -(int)MICRO_W || cx >= 16)
      continue;
    uint8_t g[5];
    microGlyph(text[i], g);
    for (int row = 0; row < MICRO_H; row++)
    {
      uint8_t bits = g[row];
      for (int col = 0; col < MICRO_W; col++)
      {
        if ((bits >> (MICRO_W - 1 - col)) & 1)
          put(cx + col, y + row, bright);
      }
    }
  }
}

void SmartGhostPlugin::render()
{
  memset(frame, 0, sizeof(frame));

  switch (scene)
  {
  case ACTIVE:
    drawInfo();
    if (mood != GONE && fade > 0)
    {
      drawGhost(ghostX, fade, false);
    }
    break;

  case WEATHER_REACT:
    drawInfo();
    drawWeather();
    break;

  case GOING_TO_SLEEP:
    drawInfo();
    drawGhost(ghostX, 255, sceneTicks > (SLEEP_IN_TICKS / 2));
    break;

  case SLEEPING:
    drawGhost(HOME_X, NIGHT_BRIGHT, true);
    drawZs(NIGHT_BRIGHT);
    break;

  case WAKING:
    drawGhost(HOME_X, 255, false);
    break;

  case LEAVING:
    if (fade > 0)
    {
      drawGhost(ghostX, fade, false);
    }
    break;

  case AWAY:
    // screen rests, nobody home
    break;

  case ARRIVING:
    drawGhost(ghostX, 255, false);
    break;

  case FOCUS:
  {
    // dim clock, Casper calm and centred, a quiet meeting progress bar
    if (haveTime)
    {
      int fd[4] = {timeinfo.tm_hour / 10, timeinfo.tm_hour % 10,
                   timeinfo.tm_min / 10, timeinfo.tm_min % 10};
      for (int i = 0; i < 4; i++)
      {
        drawDigit(i * 4, 0, fd[i], 90);
      }
    }
    drawGhost(HOME_X, 170, false);

    // progress bar along the bottom row: dim track, bright fill; the fill
    // pulses in the final 3 minutes as a gentle wrap-up nudge
    if (GhostContext.meetingEnd > GhostContext.meetingStart && haveTime)
    {
      long now = (long)time(nullptr);
      long total = GhostContext.meetingEnd - GhostContext.meetingStart;
      long elapsed = now - GhostContext.meetingStart;
      if (total > 0 && elapsed >= 0)
      {
        if (elapsed > total)
        {
          elapsed = total;
        }
        int filled = (int)(16L * elapsed / total);
        if (filled > 16)
        {
          filled = 16;
        }
        long remaining = GhostContext.meetingEnd - now;
        bool nudge = (remaining > 0 && remaining <= 180);
        uint8_t fillB = nudge ? ((tickCount % 4 < 2) ? 255 : 110) : 150;
        for (int x = 0; x < 16; x++)
        {
          put(x, 15, (x < filled) ? fillB : 25);
        }
      }
    }
    break;
  }

  case HEADSUP:
    drawInfo();
    drawGhost(HOME_X, 255, false);
    if (tickCount % 2 == 0)
    {
      drawExclaim(HOME_X + GHOST_MINI_W, GHOST_Y - 4, 255);
    }
    break;

  case DANCE:
  {
    drawGhost(ghostX, 255, false);
    if (tickerActive)
    {
      // on a track change, the name scrolls once across the top in the
      // compact font; notes pause so they don't clash with the text
      drawMicroText(tickerText, (int)musicScroll, 0, 200);
    }
    else
    {
      // otherwise three notes hover in the air above him, each bobbing
      // gently on its own slow rhythm (with rests, so they don't all move
      // at once). They sit above him rather than rising out of his body.
      static const int8_t hoverX[3] = {3, 8, 12};
      static const int8_t hoverY[3] = {1, 0, 2};
      static const uint8_t hoverPh[3] = {0, 6, 11};
      static const int8_t bob[8] = {0, 0, -1, -1, 0, 0, 0, 0}; // mostly still, occasional lift
      for (int i = 0; i < 3; i++)
      {
        int off = bob[((tickCount + hoverPh[i]) / 2) % 8];
        drawNote(hoverX[i], hoverY[i] + off, 170);
      }
    }
    break;
  }
  }

  Screen.setRenderBuffer(frame, true);
}

const char *SmartGhostPlugin::getName() const
{
  return "Smart Ghost";
}
