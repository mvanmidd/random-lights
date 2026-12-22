// Matrix patterns: Christmas patterns for a grid of LEDs, such as the NeoPixel FeatherWing
// (8 x 4). Set STRIP<n>_PATTERN_SET PATTERNS_MATRIX and the layout (MATRIX_WIDTH,
// MATRIX_HEIGHT, MATRIX_SERPENTINE, MATRIX_ROTATION; LightsConfig.h).
//
// A matrix pattern draws in picture coordinates: x from 0 (left) to matrixWidth() - 1,
// y from 0 (top) to matrixHeight() - 1, as seen after MATRIX_ROTATION. px(x, y) is the
// LED there; addDot() adds a soft dot at a fractional position. They ignore anything off
// the grid (or past the strip's LED count), and LEDs past the grid stay dark.
//
// Included by patterns.h, so the Christmas colors, hash8() and twinkle() are defined.

#pragma once

const bool MATRIX_TURNED = MATRIX_ROTATION == 90 || MATRIX_ROTATION == 270;
inline int matrixWidth() { return MATRIX_TURNED ? MATRIX_HEIGHT : MATRIX_WIDTH; }
inline int matrixHeight() { return MATRIX_TURNED ? MATRIX_WIDTH : MATRIX_HEIGHT; }

// The LED index at picture position (x, y), or -1 if it's off the grid or the strip.
int matrixIndex(int x, int y) {
  if (x < 0 || y < 0 || x >= matrixWidth() || y >= matrixHeight()) return -1;
  int col, row;  // as wired: LED 0 starts row 0
  switch (MATRIX_ROTATION) {
    case 90: col = y; row = MATRIX_HEIGHT - 1 - x; break;  // panel turned a quarter clockwise
    case 180: col = MATRIX_WIDTH - 1 - x; row = MATRIX_HEIGHT - 1 - y; break;
    case 270: col = MATRIX_WIDTH - 1 - y; row = x; break;
    default: col = x; row = y; break;
  }
  if (MATRIX_SERPENTINE && row % 2) col = MATRIX_WIDTH - 1 - col;
  int i = row * MATRIX_WIDTH + col;
  return i < numLeds ? i : -1;
}

CRGB &px(int x, int y) {
  static CRGB offGrid;  // writes off the grid land here
  int i = matrixIndex(x, y);
  if (i >= 0) return leds[i];
  offGrid = CRGB::Black;
  return offGrid;
}

// Adds color c at fractional position (x, y), split between the four nearest LEDs, so
// a moving dot glides smoothly.
void addDot(float x, float y, CRGB c) {
  int x0 = floorf(x), y0 = floorf(y);
  uint8_t fx = (x - x0) * 255, fy = (y - y0) * 255;
  for (int dy = 0; dy < 2; dy++) {
    for (int dx = 0; dx < 2; dx++) {
      uint8_t wx = dx ? fx : 255 - fx, wy = dy ? fy : 255 - fy;
      CRGB part = c;
      part.nscale8_video(scale8(wx, wy));
      px(x0 + dx, y0 + dy) += part;
    }
  }
}

void fillMatrix(CRGB c) {
  for (int y = 0; y < matrixHeight(); y++)
    for (int x = 0; x < matrixWidth(); x++) px(x, y) = c;
}

// Center of the grid, and a pixel's distance and angle from it.
inline float matrixCx() { return (matrixWidth() - 1) / 2.0f; }
inline float matrixCy() { return (matrixHeight() - 1) / 2.0f; }

// 0-255 stripes with soft but crisp edges, for a position in 1/256 stripe pairs.
uint8_t sharpStripe(uint8_t phase) {
  int sharp = ((int)sin8(phase) - 128) * 3 + 128;
  return sharp < 0 ? 0 : sharp > 255 ? 255 : sharp;
}

// ---- The patterns ----

// Tree-topper star: a warm white heart with five gold rays turning slowly, glinting.
void matrixStar() {
  uint32_t t = millis();
  float cx = matrixCx(), cy = matrixCy();
  float turn = t / 4000.0f * 2 * PI / 5;  // one ray's width every 4s
  float pulse = 0.85f + 0.15f * sinf(t / 900.0f);
  for (int y = 0; y < matrixHeight(); y++) {
    for (int x = 0; x < matrixWidth(); x++) {
      float dx = x - cx, dy = y - cy;
      float r = sqrtf(dx * dx + dy * dy);
      float ray = 0.5f + 0.5f * cosf(5 * (atan2f(dy, dx) - turn));
      ray *= ray * ray;  // narrow the rays
      float core = expf(-r * r / 1.2f);
      float glow = (core + ray * expf(-r / 2.2f) * 0.9f) * pulse;
      uint8_t level = glow >= 1 ? 255 : glow * 255;
      CRGB c = blend(XMAS_GOLD, XMAS_WARM_WHITE, core * 255);
      c.nscale8_video(level);
      c += CRGB(160, 150, 120).nscale8_video(twinkle(y * 16 + x, t, 40));
      px(x, y) = c;
    }
  }
}

// Snow falling past on midnight blue, onto a soft white drift along the bottom.
void matrixSnow() {
  const CRGB SKY = CRGB(0, 0, 30), SNOW = CRGB(200, 220, 255);
  uint32_t t = millis();
  int w = matrixWidth(), h = matrixHeight();
  fillMatrix(SKY);
  for (int x = 0; x < w; x++) {
    CRGB drift = SNOW;  // the bottom row: settled snow, shimmering gently
    drift.nscale8(70 + scale8(inoise8(x * 120, t / 8), 60));
    px(x, h - 1) = drift;
  }
  for (int x = 0; x < w; x++) {
    for (int j = 0; j < 2; j++) {  // two flakes per column
      float speed = 1.5f + hash8(x, j) / 100.0f;      // rows per second
      float period = h + 1 + hash8(x, j + 10) % h;    // rows, including time off-screen
      float y = fmodf(t / 1000.0f * speed + hash8(x, j + 20) / 16.0f, period) - 1;
      float wobble = 0.3f * sinf(t / 700.0f + x * 1.7f + j * 2.3f);
      if (y < h - 1) addDot(x + wobble, y, SNOW);
    }
  }
}

// Red and white candy cane stripes, diagonal, drifting across.
void matrixCandyCane() {
  const CRGB WHITE = CRGB(255, 255, 255);
  uint32_t shift = millis() / 10;
  for (int y = 0; y < matrixHeight(); y++)
    for (int x = 0; x < matrixWidth(); x++)
      px(x, y) = blend(WHITE, XMAS_RED, sharpStripe((x + y) * 48 - shift));
}

// A peppermint candy: red and white swirling arms turning around the center.
void matrixPeppermint() {
  const CRGB WHITE = CRGB(255, 255, 255);
  float turn = millis() / 1000.0f * 1.2f;
  float cx = matrixCx(), cy = matrixCy();
  for (int y = 0; y < matrixHeight(); y++) {
    for (int x = 0; x < matrixWidth(); x++) {
      float dx = x - cx, dy = y - cy;
      float r = sqrtf(dx * dx + dy * dy);
      float a = atan2f(dy, dx) * 3 / (2 * PI) + r * 0.25f - turn;  // 3 red arms, curling
      uint8_t phase = (uint8_t)(int32_t)(a * 256);
      px(x, y) = blend(WHITE, XMAS_RED, sharpStripe(phase));
    }
  }
}

// A glass bauble: one rich color, shaded, with a glint of light sweeping across it every
// few seconds. The color changes each sweep.
void matrixBauble() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE, CRGB(140, 0, 160)};
  const uint32_t SWEEP_MS = 5000;
  uint32_t t = millis() - patternStart;
  uint32_t n = t / SWEEP_MS, into = t % SWEEP_MS;
  uint8_t mix = into < 800 ? ease8InOutQuad(into * 255 / 800) : 255;  // crossfade from the last color
  CRGB base = blend(colors[(n + 4) % 5], colors[n % 5], mix);
  int w = matrixWidth(), h = matrixHeight();
  float cx = matrixCx(), cy = matrixCy();
  // The glint crosses from left to right during the middle of the cycle.
  float gx = -2 + (w + 4) * fminf(1.0f, fmaxf(0.0f, ((int32_t)into - 1500) / 1800.0f));
  float gy = cy - 0.6f;
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      float dx = x - cx, dy = (y - cy) * 1.6f;
      float shade = 1.0f - fminf(1.0f, sqrtf(dx * dx + dy * dy) / (cx + 1.5f)) * 0.75f;
      CRGB c = base;
      c.nscale8_video(shade * 255);
      float gdx = x - gx, gdy = y - gy;
      float glint = expf(-(gdx * gdx * 0.6f + gdy * gdy * 1.2f));
      c += CRGB(255, 255, 255).nscale8_video(glint * 220);
      px(x, y) = c;
    }
  }
}

// A little tree full of lights: evergreen shimmer, with colored bulbs here and there,
// each glowing in its own time.
void matrixTreeLights() {
  static const CRGB bulbs[] = {XMAS_RED, XMAS_GOLD, XMAS_BLUE, XMAS_WARM_WHITE, CRGB(200, 0, 120)};
  uint32_t t = millis();
  for (int y = 0; y < matrixHeight(); y++) {
    for (int x = 0; x < matrixWidth(); x++) {
      int i = y * 16 + x;
      CRGB c;
      if (hash8(i, 9) < 100) {  // a bulb
        c = bulbs[hash8(i, 10) % 5];
        c.nscale8(90 + scale8(sin8(t / (6 + hash8(i, 11) % 6) + hash8(i, 12)), 165));
      } else {
        c = CRGB(0, 90, 10);
        c.nscale8(80 + scale8(inoise8(x * 90, y * 90, t / 5), 175));
      }
      px(x, y) = c;
    }
  }
}

// A yule log fire: flames flickering up from the bottom edge.
void matrixFire() {
  uint32_t t = millis();
  int h = matrixHeight();
  for (int y = 0; y < h; y++) {
    int above = h - 1 - y;  // rows above the bottom
    for (int x = 0; x < matrixWidth(); x++) {
      // The noise field drifts upward, so flickers rise.
      int heat = inoise8(x * 70, y * 80 + t / 3, t / 12);
      heat = heat * 3 / 2 - above * 255 / h - 30;
      heat = heat < 0 ? 0 : heat > 230 ? 230 : heat;  // never quite white
      px(x, y) = HeatColor(heat);
    }
  }
}

// Ornaments popping: rings of Christmas colors swelling out from spots across the grid
// and fading, a few at a time.
void matrixBursts() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE, XMAS_WARM_WHITE};
  const uint32_t EVERY_MS = 700, LIFE_MS = 2100;
  uint32_t t = millis();
  int w = matrixWidth(), h = matrixHeight();
  fillMatrix(CRGB::Black);
  for (uint32_t k = t / EVERY_MS; k + LIFE_MS / EVERY_MS >= t / EVERY_MS && k > 0; k--) {
    float age = (t - k * EVERY_MS) / (float)LIFE_MS;  // 0 .. 1
    if (age >= 1) break;
    float bx = hash8(k, 1) % w, by = hash8(k, 2) % h;
    float radius = age * 3.5f;
    CRGB c = colors[hash8(k, 3) % 5];
    uint8_t fade = (1 - age) * (1 - age) * 255;
    for (int y = 0; y < h; y++) {
      for (int x = 0; x < w; x++) {
        float d = sqrtf((x - bx) * (x - bx) + (y - by) * (y - by));
        float on = 1 - fabsf(d - radius) / 0.9f;
        if (on <= 0) continue;
        CRGB p = c;
        p.nscale8_video(scale8(on * 255, fade));
        px(x, y) += p;
      }
    }
  }
}

// Red, gold and green melting into each other, slowly.
void matrixPlasma() {
  static const CRGBPalette16 palette(XMAS_RED, XMAS_GOLD, XMAS_GREEN, XMAS_RED);
  uint32_t t = millis();
  for (int y = 0; y < matrixHeight(); y++)
    for (int x = 0; x < matrixWidth(); x++)
      px(x, y) = ColorFromPalette(palette, inoise8(x * 50, y * 50, t / 6) + t / 80);
}

// ---- Scrolling text ----
// A 4-row font: each glyph is its rows from the top, '#' lit, separated by '/'.
// Its width is the length of its first row.

const char *glyph(char c) {
  static const char *const LETTERS[26] = {
      ".#./#.#/###/#.#",     "##./###/#.#/###",     ".##/#../#../.##",       "##./#.#/#.#/##.",
      "###/##./#../###",     "###/#../##./#..",     ".##/#../#.#/.##",       "#.#/###/#.#/#.#",
      "###/.#./.#./###",     "..#/..#/#.#/.#.",     "#.#/##./##./#.#",       "#../#../#../###",
      "#...#/##.##/#.#.#/#...#", "#..#/##.#/#.##/#..#", ".#./#.#/#.#/.#.",   "##./#.#/##./#..",
      ".#./#.#/#.#/.##",     "##./#.#/##./#.#",     ".##/#../..#/##.",       "###/.#./.#./.#.",
      "#.#/#.#/#.#/###",     "#.#/#.#/#.#/.#.",     "#...#/#.#.#/#.#.#/.#.#.", "#.#/.#./.#./#.#",
      "#.#/#.#/.#./.#.",     "###/..#/#../###",
  };
  if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
  if (c >= 'A' && c <= 'Z') return LETTERS[c - 'A'];
  if (c == '!') return "#/#/./#";
  if (c == '~') return ".#.#./#####/.###./..#..";  // a heart
  return "../../../..";                             // space (and anything unknown)
}

int glyphWidth(const char *g) {
  int w = 0;
  while (g[w] && g[w] != '/') w++;
  return w;
}

bool glyphLit(const char *g, int col, int row) {
  int w = glyphWidth(g);
  return col >= 0 && col < w && row >= 0 && row < 4 && g[row * (w + 1) + col] == '#';
}

// MATRIX_TEXT scrolling past right to left, letters alternating red and green, over a
// faint twinkle of gold.
void matrixText() {
  static const char *const text = MATRIX_TEXT;
  static const CRGB letterColors[] = {XMAS_RED, XMAS_GREEN};
  const uint32_t COLUMN_MS = 140;
  int w = matrixWidth(), top = (matrixHeight() - 4) / 2;
  int textCols = 0;
  for (const char *p = text; *p; p++) textCols += glyphWidth(glyph(*p)) + 1;
  int32_t loop = textCols + w;  // the text, then a screen of space
  int32_t start = (millis() - patternStart) / COLUMN_MS % loop;  // text column at x = 0, less w
  uint32_t t = millis();
  for (int y = 0; y < matrixHeight(); y++)
    for (int x = 0; x < w; x++) px(x, y) = CRGB(40, 20, 0).nscale8_video(twinkle(y * 16 + x, t, 50));
  for (int x = 0; x < w; x++) {
    int32_t col = start + x - w;  // column within the text
    if (col < 0) continue;
    int letter = 0;
    for (const char *p = text; *p; p++, letter++) {
      int gw = glyphWidth(glyph(*p)) + 1;
      if (col < gw) {
        const char *g = glyph(*p);
        for (int row = 0; row < 4; row++)
          if (glyphLit(g, col, row)) px(x, top + row) = letterColors[letter % 2];
        break;
      }
      col -= gw;
    }
  }
}
