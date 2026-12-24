// Matrix patterns: Christmas patterns for a grid of LEDs, such as the NeoPixel FeatherWing
// (8 x 4). Set STRIP<n>_PATTERN_SET PATTERNS_MATRIX and the layout (MATRIX_WIDTH,
// MATRIX_HEIGHT, MATRIX_SERPENTINE, MATRIX_ROTATION; LightsConfig.h).
//
// A matrix pattern draws in picture coordinates: x from 0 (left) to matrixWidth() - 1,
// y from 0 (top) to matrixHeight() - 1, as seen after MATRIX_ROTATION. px(x, y) is the
// LED there; addDot() adds a soft dot at a fractional position. They ignore anything off
// the grid (or past the strip's LED count), and LEDs past the grid stay dark.
//
// A picture taller than it's wide (MATRIX_TALL, LightsConfig.h) gets its own versions of some
// patterns, and pictures in place of the scrolling text: "Patterns for a tall grid", below.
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

// Red and white candy cane stripes, diagonal, drifting across (climbing, on a tall grid).
void matrixCandyCane() {
  const CRGB WHITE = CRGB(255, 255, 255);
  uint32_t shift = MATRIX_TALL ? 0 - millis() / 10 : millis() / 10;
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

// A glass bauble: one rich color, shaded, with a glint of light sweeping along it (across,
// or down a tall grid) every few seconds. The color changes each sweep.
void matrixBauble() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE, CRGB(140, 0, 160)};
  const uint32_t SWEEP_MS = 5000;
  uint32_t t = millis() - patternStart;
  uint32_t n = t / SWEEP_MS, into = t % SWEEP_MS;
  uint8_t mix = into < 800 ? ease8InOutQuad(into * 255 / 800) : 255;  // crossfade from the last color
  CRGB base = blend(colors[(n + 4) % 5], colors[n % 5], mix);
  int w = matrixWidth(), h = matrixHeight();
  float cx = matrixCx(), cy = matrixCy();
  // Work along the grid's long side (u) and short side (v), so the shape fits either way up.
  float cu = MATRIX_TALL ? cy : cx, cv = MATRIX_TALL ? cx : cy;
  // The glint crosses from one end to the other during the middle of the cycle.
  float gu = -2 + (2 * cu + 5) * fminf(1.0f, fmaxf(0.0f, ((int32_t)into - 1500) / 1800.0f));
  float gv = cv - 0.6f;
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      float u = MATRIX_TALL ? y : x, v = MATRIX_TALL ? x : y;
      float du = u - cu, dv = (v - cv) * 1.6f;
      float shade = 1.0f - fminf(1.0f, sqrtf(du * du + dv * dv) / (cu + 1.5f)) * 0.75f;
      CRGB c = base;
      c.nscale8_video(shade * 255);
      float gdu = u - gu, gdv = v - gv;
      float glint = expf(-(gdu * gdu * 0.6f + gdv * gdv * 1.2f));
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

// ---- Patterns for a tall grid ----
// Drawn for 4 wide x 8 tall (a FeatherWing standing on end). On a bigger grid the pictures
// sit in the middle.

// A picture 4 wide and 8 tall: 32 characters, row by row from the top. '.' is empty.
const int ART_W = 4, ART_H = 8;

// The character at grid position (x, y), or '.' outside the picture.
char artAt(const char *art, int x, int y) {
  x -= (matrixWidth() - ART_W) / 2;
  y -= (matrixHeight() - ART_H) / 2;
  if (x < 0 || y < 0 || x >= ART_W || y >= ART_H) return '.';
  return art[y * ART_W + x];
}

CRGB artColor(char c) {
  switch (c) {
    case 'R': return XMAS_RED;
    case 'G': return XMAS_GREEN;
    case 'Y': return XMAS_GOLD;
    case 'B': return XMAS_BLUE;
    case 'W': return CRGB(200, 200, 200);
    case 'O': return CRGB(255, 60, 0);  // a carrot nose
    case 'T': return CRGB(70, 25, 0);   // a tree trunk
    default: return CRGB::Black;
  }
}

// Tree-topper star with four points, the upright ones long, spinning about its vertical axis:
// its side points draw in and swing out again. Glints around it.
void matrixTallStar() {
  uint32_t t = millis();
  float cx = matrixCx(), cy = matrixCy();
  float halfW = cx + 0.5f, halfH = cy + 0.5f;
  float reach = 0.4f + 1.3f * fabsf(cosf(t / 1300.0f));  // how far the side points stick out
  float pulse = 0.88f + 0.12f * sinf(t / 700.0f);
  for (int y = 0; y < matrixHeight(); y++) {
    for (int x = 0; x < matrixWidth(); x++) {
      float dx = fabsf(x - cx) / (halfW * reach), dy = fabsf(y - cy) / (halfH * 1.6f);
      // Curved-in sides between the points: sqrt(dx) + sqrt(dy) is constant along the edge.
      float glow = (1.5f - sqrtf(dx) - sqrtf(dy)) * 1.4f * pulse;
      glow = glow < 0 ? 0 : glow > 1 ? 1 : glow;
      glow *= glow;  // a bright middle, tapering points
      CRGB c = blend(XMAS_GOLD, XMAS_WARM_WHITE, glow * 255);
      c.nscale8(glow * 255);
      c += CRGB(160, 150, 120).nscale8_video(twinkle(y * 16 + x, t, 20));
      px(x, y) = c;
    }
  }
}

// Peppermint candies stacked up, each a red and white pinwheel as wide as the grid, turning
// opposite ways like gears.
void matrixPeppermintStack() {
  const CRGB WHITE = CRGB(255, 255, 255);
  float turn = millis() / 1000.0f * 0.6f;
  float c = matrixCx();
  int w = matrixWidth();
  for (int y = 0; y < matrixHeight(); y++) {
    int candy = y / w;
    for (int x = 0; x < w; x++) {
      float a = atan2f(y % w - c, x - c) * 2 / (2 * PI);  // 2 red arms
      uint8_t phase = (uint8_t)(int32_t)((candy % 2 ? a + turn : a - turn) * 256);
      px(x, y) = blend(WHITE, XMAS_RED, sharpStripe(phase));
    }
  }
}

// A little Christmas tree: shimmering branches, bulbs ('o') glowing in their own time and
// changing color as they dim, and a twinkling star.
void matrixTree() {
  static const char *const TREE = ".YY." ".GG." "oGGG" ".Go." "GGGo" ".oG." "GoGG" ".TT.";
  static const CRGB bulbs[] = {XMAS_RED, XMAS_GOLD, XMAS_BLUE, CRGB(200, 0, 120)};
  uint32_t t = millis();
  for (int y = 0; y < matrixHeight(); y++) {
    for (int x = 0; x < matrixWidth(); x++) {
      char a = artAt(TREE, x, y);
      int i = y * 16 + x;
      CRGB c = artColor(a);
      if (a == 'o') {
        uint32_t period = 2500 + hash8(i, 11) * 8, local = t + hash8(i, 12) * 16;
        c = bulbs[(hash8(i, 10) + local / period) % 4];
        c.nscale8_video(20 + scale8(cubicwave8(local % period * 256 / period), 235));
      } else if (a == 'G') {
        c.nscale8(60 + scale8(inoise8(x * 90, y * 90, t / 5), 120));
      } else if (a == 'Y') {
        c = blend(XMAS_GOLD, XMAS_WARM_WHITE, sin8(t / 6 + x * 128));
      }
      px(x, y) = c;
    }
  }
}

// Pictures scrolling up one at a time, each stopping for a look: candy cane, stocking,
// snowman, present, bell.
void matrixPictures() {
  static const char *const PICTURES[] = {
      ".WR." "R..W" "W..R" "...W" "...R" "...W" "...R" "...W",  // candy cane
      ".WWW" ".WWW" ".RRR" ".RRR" ".RRR" "RRRR" "RRRR" "RRR.",  // stocking
      ".BB." "BBBB" "W..W" "WOWW" "RRRR" "WWWW" "WW.W" "WWWW",  // snowman: hat, eyes, nose, scarf
      "Y..Y" ".YY." "GRRG" "GRRG" "RRRR" "GRRG" "GRRG" "....",  // present
      ".RR." ".YY." ".YY." "YYYY" "YYYY" "YYYY" ".WW." "....",  // bell
  };
  const uint32_t COUNT = sizeof(PICTURES) / sizeof(PICTURES[0]);
  const uint32_t SHOW_MS = 3500, SCROLL_MS = 900;
  uint32_t t = millis() - patternStart;
  uint32_t n = t / SHOW_MS, into = t % SHOW_MS;
  int h = matrixHeight();
  // Scrolls in from below at the start of its turn, pushing the last one off the top (with a
  // dark row between them).
  int up = into < SCROLL_MS ? (int)(ease8InOutQuad(into * 255 / SCROLL_MS) * (h + 1) / 255) : h + 1;
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < matrixWidth(); x++) {
      char a = '.';
      if (y + up > h) a = artAt(PICTURES[n % COUNT], x, y + up - h - 1);
      else if (y + up < h && n > 0) a = artAt(PICTURES[(n - 1) % COUNT], x, y + up);
      px(x, y) = artColor(a);
    }
  }
}

// A candle in a gold holder: a red and white striped stick, with a flame swaying and
// flickering above it and lighting the air around.
void matrixCandle() {
  uint32_t t = millis();
  int w = matrixWidth(), h = matrixHeight();
  float cx = matrixCx();
  int top = h / 2;  // the candle's first row
  float level = 0.75f + inoise8(t / 3) / 1024.0f;
  float sway = (inoise8(t / 4, 5000) - 128) / 128.0f;  // about -1 .. 1
  float tall = 2.6f + inoise8(t / 3, 9000) / 128.0f;   // flame height, rows
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      float up = top - y;  // rows above the candle's top
      float dx = x - cx - (up > 0 ? sway * up * 0.3f : 0);
      float r = sqrtf(dx * dx + (up - 1.5f) * (up - 1.5f));
      CRGB c = CRGB(90, 30, 2).nscale8(expf(-r * r / 6) * level * 255);  // the glow
      if (y == h - 1) {
        c += XMAS_GOLD;
      } else if (y >= top && fabsf(x - cx) < w / 4.0f) {
        c = (x + y) % 3 ? CRGB(150, 140, 120) : XMAS_RED;
      } else if (up > 0) {
        float at = up / tall;                          // 0 at the wick, 1 at the tip
        float half = 1.25f * (1 - at) + 0.35f;         // narrowing towards the tip
        float in = (1 - fabsf(dx) / half) * 1.6f;      // 1 in the flame's middle
        in = at >= 1.15f || in <= 0 ? 0 : in > 1 ? 1 : in;
        CRGB flame = blend(CRGB(255, 170, 50), CRGB(255, 60, 0), at >= 1 ? 255 : (int)(at * 255));
        c += flame.nscale8(in * level * 255);
      }
      px(x, y) = c;
    }
  }
}

// Fireworks: a gold rocket climbs from the bottom, bursts near the top in a Christmas color,
// and its sparks spread, droop and fade.
void matrixFireworks() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN, XMAS_GOLD, XMAS_BLUE, XMAS_WARM_WHITE};
  const uint32_t EVERY_MS = 2600, RISE_MS = 900;
  uint32_t t = millis() - patternStart;
  uint32_t n = t / EVERY_MS, into = t % EVERY_MS;
  int h = matrixHeight();
  float x = matrixCx() + (hash8(n, 1) / 255.0f - 0.5f);
  float peak = h * 0.25f + hash8(n, 2) / 255.0f;
  fillMatrix(CRGB::Black);
  if (into < RISE_MS) {
    float left = 1 - into / (float)RISE_MS;  // slows as it nears the top
    float y = peak + (h - peak) * left * left;
    for (int k = 0; k < 4; k++) {
      CRGB c = k ? XMAS_GOLD : XMAS_WARM_WHITE;
      addDot(x, y + k * 0.8f, c.nscale8_video(255 >> k));
    }
    return;
  }
  float age = (into - RISE_MS) / (float)(EVERY_MS - RISE_MS);  // 0 .. 1
  float out = 1 - (1 - age) * (1 - age);                      // fast, then slowing
  uint8_t fade = (1 - age) * 255;
  const int SPARKS = 8;
  for (int k = 0; k < SPARKS; k++) {
    float a = (k + hash8(n, 3) / 255.0f) * 2 * PI / SPARKS;
    CRGB c = colors[(hash8(n, 4) + (k % 2 ? 0 : hash8(n, 5) % 2)) % 5];  // one color, or two
    addDot(x + cosf(a) * out * 2.2f, peak + sinf(a) * out * 2.6f + age * age * 3, c.nscale8_video(fade));
  }
  if (age < 0.15f) addDot(x, peak, CRGB(255, 220, 180));  // the flash
}

// Red and green ribbons winding up around an invisible pole, bright in front and dim
// behind, with gold glints.
void matrixRibbons() {
  static const CRGB colors[] = {XMAS_RED, XMAS_GREEN};
  uint32_t t = millis();
  float cx = matrixCx();
  for (int y = 0; y < matrixHeight(); y++) {
    float turn = y * 0.6f + t / 650.0f;
    for (int x = 0; x < matrixWidth(); x++) {
      CRGB c = CRGB(120, 70, 10).nscale8_video(twinkle(y * 16 + x, t, 15));
      for (int k = 0; k < 2; k++) {
        float a = turn + k * PI;
        float d = fabsf(x - cx - cx * sinf(a));
        if (d >= 1) continue;
        float front = 0.5f + 0.5f * cosf(a);  // 1 nearest, 0 at the back
        CRGB ribbon = colors[k];
        c += ribbon.nscale8_video((1 - d) * (0.04f + 0.96f * front * front) * 255);
      }
      px(x, y) = c;
    }
  }
}
