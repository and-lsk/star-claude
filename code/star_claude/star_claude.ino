// STAR CLAUDE: light-up Christmas tree star. ~300 WS2812B LEDs + Arduino Nano
// Fan-made and non-commercial. Not affiliated with Anthropic.
//
// On power-up: a short intro, then 37 modes change by themselves every 2 seconds (AUTO_MS).
// The selected mode and brightness are remembered after power-off.
// NOTE: some modes flash and strobe (storm, disco, police, intro).
//
// WIRING (power supply must be 5 V!)
//   +5V of the supply -> 5V of the strip directly, NOT through the 5V pin of the Nano
//   GND of the supply -> GND of the strip AND GND of the Nano
//   Feed power at the start, middle and end of the strip
//   D6 -> 330 Ohm resistor -> DIN of the strip
//   Push button between D2 and GND (optional)
//   Current is limited in software, see MAX_MA below
//
// CONTROLS
//   Button: short press = stop on this mode / next mode, hold = brightness
//   After the last mode the auto cycle starts again
//   From a computer (Serial Monitor, 9600 baud):
//     a = auto, n = next, + and - = brightness, 0 = off/on
//     modes in order: 1..9, q w e r t y u i o p, s d f h j k l, z x c v b, m , . / ; '
//     g = calm flow,  ? = frames per second

#include <FastLED.h>
#include <EEPROM.h>

// ---------- SETTINGS ----------
#define NUM_LEDS     300
#define DATA_PIN     6
#define BUTTON_PIN   2
#define COLOR_ORDER  GRB
#define RAYS         12     // number of rays around the circle
#define AUTO_MS      2000   // how long each mode stays on, ms
#define MIN_LIGHT    20     // no LED goes darker than this (0-255)
#define MAX_MA       1800   // current limit for the LEDs, mA: brightness is reduced to stay below it.
                            // 1800 suits a 5 V / 2 A supply. Raise it ONLY if your supply and wires can take it
#define RAY_SHIFT    0      // if waves do not run from the center to the tips, try 0..24
// -------------------------------


const uint8_t LEVELS[] = {50, 110, 180, 255};
const uint8_t LEVEL_COUNT = sizeof(LEVELS);

CRGB leds[NUM_LEDS];
uint8_t mix = 255;   // smooth transition between modes: grows from 10 to 255

// Set an LED color. During a transition it blends in gradually
void putColor(uint16_t i, CRGB c) {
  if (mix == 255) leds[i] = c;
  else nblend(leds[i], c, mix);
}

// ---------- COLOR SETS ----------
const TProgmemRGBPalette16 PAL_SUNSET PROGMEM = {
  0xFF0000, 0xFF2000, 0xFF5000, 0xFF8000, 0xFFA000, 0xFF5000, 0xFF0030, 0xFF0070,
  0xD000A0, 0x9000C0, 0xD000A0, 0xFF0070, 0xFF0030, 0xFF2000, 0xFF5000, 0xFF2000 };
const TProgmemRGBPalette16 PAL_NEON PROGMEM = {
  0xFF00C0, 0xFF00C0, 0xA000FF, 0x0040FF, 0x00FFFF, 0x00FFFF, 0x00FF60, 0x60FF00,
  0xC0FF00, 0xC0FF00, 0xFFA000, 0xFF2000, 0xFF0060, 0xFF00C0, 0xA000FF, 0xFF00C0 };
const TProgmemRGBPalette16 PAL_FIRE PROGMEM = {
  0xFF0000, 0xFF1000, 0xFF3000, 0xFF6000, 0xFF9000, 0xFFC000, 0xFF9000, 0xFF6000,
  0xFF3000, 0xFF0000, 0xC00000, 0xFF2000, 0xFF8000, 0xFFB000, 0xFF5000, 0xFF1000 };
const TProgmemRGBPalette16 PAL_ICE PROGMEM = {
  0x0000FF, 0x0040FF, 0x0080FF, 0x00C0FF, 0x00FFFF, 0x00FFB0, 0x00FFFF, 0x00A0FF,
  0x0050FF, 0x3000FF, 0x7000FF, 0x3000FF, 0x0050FF, 0x00A0FF, 0x00FFD0, 0x0060FF };
const TProgmemRGBPalette16 PAL_TOXIC PROGMEM = {
  0x00FF00, 0x40FF00, 0x80FF00, 0xC0FF00, 0xFFE000, 0xC0FF00, 0x60FF00, 0x00FF20,
  0x00FF70, 0x00E0A0, 0x00FF70, 0x00FF20, 0x60FF00, 0xFFE000, 0xC0FF00, 0x40FF00 };
const TProgmemRGBPalette16 PAL_CANDY PROGMEM = {
  0xFF0080, 0xFF0040, 0xFF0000, 0xFF4000, 0xFF0060, 0xFF00B0, 0xC000FF, 0x8000FF,
  0xC000FF, 0xFF00B0, 0xFF0060, 0xFF6000, 0xFFA000, 0xFF4000, 0xFF0040, 0xFF00A0 };

CRGBPalette16 pal = RainbowColors_p;
uint8_t palShift = 0;

void newColors() {
  static uint8_t last = 0;
  last = (last + random8(1, 8)) % 8;             // never the same set twice in a row
  switch (last) {
    case 0: pal = RainbowColors_p; break;
    case 1: pal = PAL_SUNSET;      break;
    case 2: pal = PAL_NEON;        break;
    case 3: pal = PAL_FIRE;        break;
    case 4: pal = PAL_ICE;         break;
    case 5: pal = PAL_TOXIC;       break;
    case 6: pal = PAL_CANDY;       break;
    case 7: pal = PartyColors_p;   break;
  }
}

CRGB color(uint8_t index, uint8_t v) {
  return ColorFromPalette(pal, index, v, LINEARBLEND);
}

// Brightness v; the color comes from the set by position and drifts
void put(uint16_t i, uint8_t v) {
  if (v < MIN_LIGHT) v = MIN_LIGHT;
  putColor(i, color((uint8_t)(i * 64 / 75) + palShift, v));
}

// Light up a piece without dimming what is already brighter
void flashColor(uint16_t pos, uint8_t len, CRGB c) {
  for (uint8_t j = 0; j < len; j++) leds[(pos + j) % NUM_LEDS] |= c;
}
void flash(uint16_t pos, uint8_t len, uint8_t v) {
  flashColor(pos, len, color(random8(), v));
}

// Fade everything: keep 255 = slow, 200 = fast
void fade(uint8_t keep) {
  for (uint16_t i = 0; i < NUM_LEDS; i++) leds[i].nscale8(keep);
}

// Strong contrast: dark gets darker, bright stays bright
uint8_t deep(uint8_t v) {
  return dim8_raw(v);
}

// How close an LED is to the ray tip: 0 = center, 255 = tip
const uint16_t RAY_STEP = 65536UL * RAYS / NUM_LEDS;
uint8_t tip(uint16_t i) {
  return triwave8((uint16_t)((i + RAY_SHIFT) * RAY_STEP) >> 8);
}
uint8_t rayOf(uint16_t i) {
  return ((i + RAY_SHIFT) % NUM_LEDS) * RAYS / NUM_LEDS;
}

// Twinkle of one LED: each has its own phase and speed
uint16_t seed;
uint8_t twinkle(uint32_t t) {
  seed = seed * 2053 + 13849;
  uint8_t speed = 2 + ((seed >> 4) & 3);
  return deep(sin8((seed >> 8) + (uint8_t)((t * speed) >> 4)));
}

// Shimmer: every LED breathes on its own
void fxShimmer() {
  uint32_t t = millis();
  seed = 1137;
  for (uint16_t i = 0; i < NUM_LEDS; i++) put(i, twinkle(t));
}

// Silk: two waves flowing against each other
void fxSilk() {
  uint8_t a = millis() / 6, b = millis() / 9;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    put(i, deep(qadd8(scale8(sin8(i * 5 + a), sin8(i * 3 - b)), 25)));
  }
}

// Burst: waves of light run from the center to the tips
void fxBurst() {
  uint8_t t = millis() / 4;
  for (uint16_t i = 0; i < NUM_LEDS; i++) put(i, deep(sin8(tip(i) - t)));
}

// Diamond: fast sharp sparkles
void fxDiamond() {
  fade(205);
  for (uint8_t k = 0; k < 22; k++) flash(random16(NUM_LEDS), 1, 255);
}

// Spiral: wave to the tips, each ray slightly later than the previous one
void fxSpiral() {
  uint8_t t = millis() / 5;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    put(i, deep(sin8(tip(i) / 2 + rayOf(i) * 43 - t)));
  }
}

// Comets with long tails
void fxComets() {
  uint8_t t = millis() / 5;
  for (uint16_t i = 0; i < NUM_LEDS; i++) put(i, deep((uint8_t)(i * 128 / 25 - t)));
}

// Liquid light: living blobs
void fxLiquid() {
  uint16_t t = millis() / 3;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t n = inoise8(i * 22, t);
    n = qsub8(n, 70);
    put(i, deep(qadd8(n, n)));
  }
}

// Ray shimmer: every ray breathes in its own rhythm
void fxRayShimmer() {
  uint8_t v[RAYS];
  uint32_t t = millis();
  seed = 4242;
  for (uint8_t r = 0; r < RAYS; r++) v[r] = twinkle(t * 2);
  for (uint16_t i = 0; i < NUM_LEDS; i++) put(i, v[rayOf(i)]);
}

// Sparkle wave: sparks gather and run around
void fxSparkleWave() {
  uint32_t t = millis();
  uint8_t turn = t / 7;
  seed = 777;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t wave = sin8(i * 64 / 25 - turn);
    put(i, qadd8(scale8(twinkle(t * 3), wave), deep(wave) / 3));
  }
}

// Bloom: light grows from the center to the tips and back
void fxBloom() {
  uint8_t r = beatsin8(50, 0, 255);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t d = tip(i);
    put(i, d <= r ? 255 : 255 - qmul8(d - r, 3));
  }
}

// Cross: two colors fly through each other
void fxCross() {
  uint8_t t = millis() / 5;
  CRGB one = color(palShift, 255), two = color(palShift + 110, 255);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t p = i * 64 / 25;
    CRGB a = one, b = two;
    a.nscale8(deep(p - t));
    b.nscale8(deep(255 - (uint8_t)(p + t)));
    putColor(i, a + b);
  }
}

// Storm: lightning strikes in pieces and fades fast
void fxStorm() {
  fade(200);
  if (random8() < 50) flash(random16(NUM_LEDS), random8(25, 90), 255);
  if (random8() < 90) flash(random16(NUM_LEDS), 4, 160);
}

// Carousel: wide beams of light rotate
void fxCarousel() {
  uint8_t t = millis() / 5;
  for (uint16_t i = 0; i < NUM_LEDS; i++) put(i, deep(cubicwave8(i * 64 / 25 * 2 - t)));
}

// Heart: a double beat spreads from the center to the tips
void fxHeart() {
  uint16_t t = millis() % 1000;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    int16_t age = (int16_t)t - tip(i) / 2;
    uint8_t v = 0;
    if (age >= 260 && age < 515) v = 515 - age;
    else if (age >= 0 && age < 255) v = 255 - age;
    put(i, deep(v));
  }
}

// Claude spinner: opens up while the tips sparkle
void fxSpinner() {
  uint32_t t = millis();
  uint8_t r = beatsin8(40, 60, 255);
  seed = 2026;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t tw = twinkle(t * 3);
    uint8_t d = tip(i);
    put(i, d < r ? qadd8(90, scale8(tw, 165)) : tw / 4);
  }
}

// Colorful shimmer
void fxColorShimmer() {
  uint32_t t = millis();
  uint8_t shift = t / 40;
  seed = 1137;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t v = twinkle(t);
    putColor(i, CHSV(shift + (seed & 0xFF), 235, v));
  }
}

// Rainbow silk: moving rainbow with waves on top
void fxColorSilk() {
  uint32_t t = millis();
  uint8_t a = t / 6, b = t / 9, shift = t / 14;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t v = deep(qadd8(scale8(sin8(i * 5 + a), sin8(i * 3 - b)), 40));
    putColor(i, CHSV(i * 64 / 75 + shift, 240, v));
  }
}

// Color burst: colors run in waves from the center to the tips
void fxColorBurst() {
  uint32_t t = millis();
  uint8_t w = t / 4, shift = t / 12;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t d = tip(i);
    putColor(i, CHSV(shift - d / 2, 240, qadd8(deep(sin8(d - w)), 30)));
  }
}

// Six colored comets with long tails
void fxColorComets() {
  uint16_t t = millis() / 5;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint16_t p = i * 128 / 25 + (1536 - t % 1536);
    putColor(i, CHSV((p >> 8) % 6 * 43, 235, deep(p & 0xFF)));
  }
}

// Lava: red, orange and yellow flow
void fxLava() {
  uint16_t t = millis() / 3;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t n = qsub8(inoise8(i * 22, t), 60);
    putColor(i, HeatColor(qadd8(n, n / 2)));
  }
}

// Aurora: color and brightness drift separately
void fxAurora() {
  uint16_t t = millis() / 4;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t n = qsub8(inoise8(i * 20, t), 60);
    uint8_t h = inoise8(i * 9 + 5000, t / 2);
    putColor(i, CHSV(h * 2, 230, deep(qadd8(n, n))));
  }
}

// Fireworks: colored flashes spread from random points
void fxFireworks() {
  static uint16_t center[5];
  static uint16_t born[5];
  static uint8_t hue[5];
  fade(215);
  uint16_t now = millis();
  for (uint8_t k = 0; k < 5; k++) {
    uint16_t age = now - born[k];
    if (age > 600U + k * 110U) {
      born[k] = now;
      center[k] = random16(NUM_LEDS);
      hue[k] = random8();
      age = 0;
    }
    uint16_t r = age / 10;
    if (r < 60) {
      CRGB c = CHSV(hue[k], 240, 255 - r * 3);
      flashColor(center[k] + r, 6, c);
      flashColor(center[k] + NUM_LEDS - r, 6, c);
    }
  }
}

// Every ray in its own color, colors rotate, tips shimmer
void fxColorRays() {
  uint32_t t = millis();
  uint8_t shift = t / 10;
  seed = 909;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t v = 255 - scale8(tip(i), twinkle(t * 3));
    putColor(i, CHSV(rayOf(i) * 64 / 3 + shift, 240, v));
  }
}

// Equalizer: rays jump up and down as if to music
void fxEqualizer() {
  static uint8_t height[RAYS], target[RAYS];
  EVERY_N_MILLISECONDS(120) {
    for (uint8_t r = 0; r < RAYS; r++) target[r] = random8(40, 255);
  }
  for (uint8_t r = 0; r < RAYS; r++) height[r] = lerp8by8(height[r], target[r], 80);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t d = tip(i);
    bool lit = d <= height[rayOf(i)];
    putColor(i, lit ? CRGB(CHSV(96 - scale8(d, 96), 255, 255)) : CRGB(0, 0, 25));
  }
}

// Wipe: a new color runs around the star in half a second
void fxWipe() {
  uint16_t t = millis() % 4000;
  uint16_t pos = (uint32_t)(t % 500) * NUM_LEDS / 500;
  CRGB c = CHSV((t / 500) * 96 + palShift, 255, 255);
  for (uint16_t i = 0; i <= pos; i++) leds[i] = c;
}

// Theater sign: running stripes of two colors
void fxTheater() {
  uint8_t step = (millis() / 70) % 12;
  CRGB one = color(palShift, 255), two = color(palShift + 128, 255);
  for (uint16_t i = 0; i < NUM_LEDS; i++) putColor(i, (i + step) % 12 < 6 ? one : two);
}

// Police lights: red and blue rotate
void fxPolice() {
  uint8_t t = millis() / 3;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t p = (uint8_t)(i * 64 / 75) + t;
    uint8_t v = deep(255 - (uint8_t)(p * 2));
    putColor(i, p < 128 ? CRGB(v, 0, 0) : CRGB(0, 0, v));
  }
}

// Juggle: eight colored spots fly back and forth
void fxJuggle() {
  fade(225);
  for (uint8_t k = 0; k < 8; k++) {
    flashColor(beatsin16(k * 2 + 14, 0, NUM_LEDS - 1), 8, CHSV(k * 32, 240, 255));
  }
}

// Confetti: scattered random colors
void fxConfetti() {
  fade(225);
  for (uint8_t k = 0; k < 14; k++) leds[random16(NUM_LEDS)] = CHSV(random8(), 240, 255);
}

// Plasma: colors mix in acid swirls
void fxPlasma() {
  uint32_t t = millis();
  uint8_t a = t / 5, b = t / 7, c = t / 11;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t h = sin8(i * 3 + a) / 2 + sin8(i * 7 - b) / 2 + c;
    putColor(i, CHSV(h, 245, 255));
  }
}

// Disco: rays change color sharply and out of sync
void fxDisco() {
  EVERY_N_MILLISECONDS(90) {
    uint8_t ray = random8(RAYS);
    CRGB c = CHSV(random8(), 245, 255);
    for (uint16_t i = 0; i < NUM_LEDS; i++) if (rayOf(i) == ray) leds[i] = c;
  }
}

// Claude: warm orange breathing, white sparks on the tips
const CRGB CLAUDE = CRGB(255, 85, 25);
void fxClaude() {
  uint32_t t = millis();
  uint8_t breath = beatsin8(40, 120, 255);
  seed = 31;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    CRGB c = CLAUDE;
    c.nscale8_video(breath);
    uint8_t spark = scale8(twinkle(t * 3), tip(i));
    putColor(i, c + CRGB(spark, spark, spark));
  }
}

// Meteors: white heads with colored tails
void fxMeteors() {
  uint16_t t = millis() / 4;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint16_t p = i * 128 / 25 + (1536 - t % 1536);
    uint8_t v = deep(p & 0xFF);
    CRGB c = CHSV((p >> 8) * 43 + palShift, 255 - scale8(v, v), v);
    putColor(i, c);
  }
}

// Starry night: blue and purple drift, white stars twinkle on top
void fxNight() {
  uint32_t t = millis();
  seed = 999;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint8_t n = inoise8(i * 15, t / 4);
    CRGB c = CHSV(150 + n / 3, 255, 40 + n / 2);
    uint8_t star = twinkle(t * 2);
    star = star > 200 ? (star - 200) * 4 : 0;
    putColor(i, c + CRGB(star, star, star));
  }
}

// ---------- BRIGHT FLOWS AROUND THE OUTLINE ----------

// Rainbow run: full brightness, colors flow along the outline
void fxRainbowRun() {
  uint8_t t = millis() / 4;
  for (uint16_t i = 0; i < NUM_LEDS; i++) putColor(i, CHSV((uint8_t)(i * 64 / 25) - t, 255, 255));
}

// Mirror: two rainbows flow towards each other and merge on the other side
void fxMirror() {
  uint8_t t = millis() / 5;
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    uint16_t d = i < NUM_LEDS / 2 ? i : NUM_LEDS - 1 - i;
    putColor(i, CHSV((uint8_t)(d * 64 / 25) - t, 255, 255));
  }
}

// Snake: two colors crawl along the outline in long gradients, everything lit
void fxGradient() {
  uint8_t t = millis() / 6;
  CRGB one = color(palShift, 255), two = color(palShift + 128, 255);
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    putColor(i, blend(one, two, cubicwave8((uint8_t)(i * 32 / 25) * 2 - t)));
  }
}

// Calm flow
void fxFlow() {
  for (uint16_t i = 0; i < NUM_LEDS; i++) put(i, 255);
}

typedef void (*Effect)();
const Effect EFFECTS[] = {
  fxClaude, fxPlasma, fxBurst, fxFireworks, fxMeteors, fxEqualizer,
  fxColorShimmer, fxSpiral, fxTheater, fxNight, fxLiquid, fxDisco,
  fxColorSilk, fxCross, fxConfetti, fxBloom, fxPolice,
  fxColorRays, fxDiamond, fxLava, fxCarousel, fxWipe,
  fxAurora, fxHeart, fxJuggle, fxSparkleWave, fxColorBurst,
  fxStorm, fxComets, fxRayShimmer, fxSilk, fxShimmer, fxSpinner,
  fxRainbowRun, fxMirror, fxGradient,
  fxFlow
};
const uint8_t EFFECT_COUNT = sizeof(EFFECTS) / sizeof(EFFECTS[0]);
const uint8_t AUTO_COUNT = EFFECT_COUNT;     // the calm flow is part of the cycle too

uint8_t effect = 0;
bool isAuto = true;
bool isOn = true;
uint32_t effectSince = 0;
uint8_t level = LEVEL_COUNT - 1;   // starts at full brightness, within the MAX_MA limit

uint16_t frames = 0;

// Memory: mode and brightness survive power-off
const uint8_t MEMORY_MARK = 0xC5;
void remember() {
  EEPROM.update(0, MEMORY_MARK);
  EEPROM.update(1, isAuto ? 255 : effect);
  EEPROM.update(2, level);
}
void recall() {
  if (EEPROM.read(0) != MEMORY_MARK) return;
  uint8_t fx = EEPROM.read(1), l = EEPROM.read(2);
  if (fx < EFFECT_COUNT) { effect = fx; isAuto = false; }
  if (l < LEVEL_COUNT) level = l;
}

void begin(uint8_t fx) {
  effect = fx;
  effectSince = millis();
  frames = 0;
  newColors();
}

void setEffect(uint8_t fx) {
  begin(fx);
  isAuto = false;
  isOn = true;
  remember();
  Serial.print(F("Mode "));
  Serial.println(effect + 1);
}

void startAuto() {
  begin(0);
  isAuto = true;
  isOn = true;
  remember();
  Serial.println(F("Auto"));
}

void nextEffect() {
  if (effect + 1 >= EFFECT_COUNT) startAuto();
  else setEffect(effect + 1);
}

void setLevel(uint8_t l) {
  level = l;
  FastLED.setBrightness(LEVELS[level]);
  remember();
  Serial.print(F("Brightness "));
  Serial.println(level + 1);
}

void readButton() {
  static bool stable = HIGH, lastRaw = HIGH, held = false;
  static uint32_t changedAt = 0, stepAt = 0;
  uint32_t now = millis();
  bool raw = digitalRead(BUTTON_PIN);

  if (raw != lastRaw) {
    lastRaw = raw;
    changedAt = now;
  }
  if (raw != stable && now - changedAt > 30) {   // debounce
    stable = raw;
    if (stable == LOW) {
      held = false;
      stepAt = now;
    } else if (!held) {
      if (isAuto) setEffect(effect);             // stop on the mode that is showing now
      else nextEffect();
    }
  }
  if (stable == LOW && now - stepAt > 700) {     // button is being held
    held = true;
    stepAt = now;
    setLevel((level + 1) % LEVEL_COUNT);
  }
}

void readSerial() {
  static const char KEYS[] = "123456789qwertyuiopsdfhjklzxcvbm,./;'";
  while (Serial.available()) {
    char c = Serial.read();
    const char *k = c ? strchr(KEYS, c) : NULL;
    if (k && k - KEYS < AUTO_COUNT) setEffect(k - KEYS);
    else if (c == 'g') setEffect(EFFECT_COUNT - 1);
    else if (c == '?') {
      Serial.print(F("Frames per second "));
      Serial.println(frames * 1000UL / (millis() - effectSince + 1));
    }
    else if (c == 'a') startAuto();
    else if (c == 'n') nextEffect();
    else if (c == '+' && level < LEVEL_COUNT - 1) setLevel(level + 1);
    else if (c == '-' && level > 0) setLevel(level - 1);
    else if (c == '0') isOn = !isOn;
  }
}

// Intro: rays light up orange one by one, then a white flash
void intro() {
  uint32_t start = millis();
  while (millis() - start < 3200) {
    uint16_t t = millis() - start;
    if (t < 2160) {
      uint8_t lit = t / 180;                    // how many rays are already lit
      for (uint16_t i = 0; i < NUM_LEDS; i++) {
        CRGB c = CLAUDE;
        if (rayOf(i) > lit) c = CRGB::Black;
        else if (rayOf(i) == lit) c.nscale8_video((t % 180) * 255 / 180);
        leds[i] = c;
      }
    } else if (t < 2460) {
      uint8_t w = (t - 2160) * 255 / 300;       // orange turns white
      fill_solid(leds, NUM_LEDS, CLAUDE + CRGB(w, w, w));
    } else {
      uint8_t w = 255 - (t - 2460) * 255 / 740; // the flash fades back to orange
      fill_solid(leds, NUM_LEDS, CLAUDE + CRGB(w, w, w));
    }
    FastLED.show();
  }
}

void setup() {
  Serial.begin(9600);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  recall();
  FastLED.addLeds<WS2812B, DATA_PIN, COLOR_ORDER>(leds, NUM_LEDS)
    .setCorrection(TypicalLEDStrip);            // honest white and clean colors
  if (MAX_MA) FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MA);
  FastLED.setBrightness(LEVELS[level]);
  intro();
  newColors();
  Serial.println(isAuto ? F("Star is ready, auto cycle") : F("Star is ready, mode from memory"));
  effectSince = millis();
}

void loop() {
  readButton();
  readSerial();

  if (isAuto && millis() - effectSince >= AUTO_MS) {
    begin((effect + 1) % AUTO_COUNT);
  }

  EVERY_N_MILLISECONDS(20) {
    uint32_t age = millis() - effectSince;      // quarter-second transition
    mix = age > 245 ? 255 : 10 + age;
    palShift = millis() / 12;
    frames++;
    if (isOn) EFFECTS[effect]();
    else FastLED.clear();
    FastLED.show();
  }
}
