#include <TFT_eSPI.h>
#include <SPI.h>
#include <WiFi.h>
#include <time.h>

TFT_eSPI tft = TFT_eSPI();
TFT_eSprite spr = TFT_eSprite(&tft);

// Screen resolution (landscape)
#define SCREEN_W 320
#define SCREEN_H 240
#define HORIZON_Y 108

// Built-in RGB LED on the ESP32-2432S028
#define LED_R 4
#define LED_G 16
#define LED_B 17
#define LED_ACTIVE_LOW true // Set to false if your board uses active-high logic

// WiFi & Time settings (leave WIFI_SSID empty for direct offline mode)
const char* WIFI_SSID = "YOUR_SSID";
const char* WIFI_PASS = "YOUR_PASSWORD";
const char* TZ_INFO   = "CET-1CEST,M3.5.0,M10.5.0/3"; // Dutch timezone (NL)

// Fallback start time if there is no WiFi or the connection fails
int fallbackHour = 21;
int fallbackMinute = 45;
int fallbackSecond = 0;
unsigned long lastSecondTick = 0;
bool timeSynced = false;



// Grid settings
#define COLS 17          // Odd number for a nice central path
#define ROWS 14          // Number of rows in terms of depth
#define Z_STEP 18.0f     // Distance between rows in 3D space
#define FOV 155.0f       // Perspective / field of view

// Color palette (RGB565)
#define COL_MOUNTAIN 0x0008 // Very dark blue/black for filling in mountains

// Elevation map of the terrain
float terrain[ROWS][COLS];
float zOffset = 0.0f;
float speed = 4.85f;    

// Starry sky
#define NUM_STARS 65
int16_t starX[NUM_STARS];
int16_t starY[NUM_STARS];
uint16_t starCol[NUM_STARS];

// Added dynamism for the stars
float starPhase[NUM_STARS];
float starSpeed[NUM_STARS];
uint8_t starBaseBright[NUM_STARS];

// Shooting star
bool shootingActive = false;
float shootX = 0.0f;
float shootY = 0.0f;
float shootVx = 0.0f;
float shootVy = 0.0f;
uint8_t shootLife = 0;
unsigned long nextShootTime = 0;


struct Point2D {
  int16_t x;
  int16_t y;
};

// Smoothstep curve for a smoother color transition
float smoothstep(float t) {
  t = constrain(t, 0.0f, 1.0f);
  return t * t * (3.0f - 2.0f * t);
}

// 2x2 Bayer dither value (-0.375 to +0.375) to soften 16-bit color banding
float bayerDither(int x, int y) {
  static const uint8_t bayer[2][2] = {
    { 0, 2 },
    { 3, 1 }
  };
  return ((float)bayer[y & 1][x & 1] / 4.0f) - 0.375f;
}

// Generates a new row with random mountains on the sides and a valley in the middle
void generateRow(int rowIdx) {
  int center = COLS / 2;
  for (int c = 0; c < COLS; c++) {
    int distFromCenter = abs(c - center);

    if (distFromCenter <= 1) {
      terrain[rowIdx][c] = random(-2, 3);
    } else if (distFromCenter == 2) {
      terrain[rowIdx][c] = random(4, 18);
    } else {
      float factor = (float)(distFromCenter - 2) / (center - 2);
      float baseHeight = 25.0f + factor * 55.0f;
      float spike = (random(0, 100) < 35) ? random(15, 42) : random(-12, 12);
      terrain[rowIdx][c] = constrain(baseHeight + spike, 8.0f, 115.0f);
    }
  }
}

// Synthwave evening glow: smooth magenta fade for the setting sun
void updateSunPinkLed() {
// Slow, gentle fade for an evening glow (adjust 0.0008f for faster/slower)
  float speed = 0.0008f;

// Wave from 0.0 (low) to 1.0 (full) using smoothstep for smooth ends
  float wave = (sinf(millis() * speed) + 1.0f) * 0.5f;
  float smooth = wave * wave * (3.0f - 2.0f * wave);

// Between ~28% (deep evening glow) and 100% (full synthwave magenta)
  float minLevel = 0.45f;
  float level = minLevel + (1.0f - minLevel) * smooth;

// Synthwave magenta: adjust B (e.g., 255 for bright magenta, 170–200 for warm neon-magenta)
  float rBase = 255.0f * level;
  float gBase = 0.0f;
  float bBase = 210.0f * level;

  uint8_t r = (uint8_t)constrain(rBase, 0.0f, 255.0f);
  uint8_t g = (uint8_t)constrain(gBase, 0.0f, 255.0f);
  uint8_t b = (uint8_t)constrain(bBase, 0.0f, 255.0f);

  if (LED_ACTIVE_LOW) {
    r = 255 - r;
    g = 255 - g;
    b = 255 - b;
  }

  ledcWrite(LED_R, r);
  ledcWrite(LED_G, g);
  ledcWrite(LED_B, b);
}

// Trigger the same synthwave-magenta glow when a separate function call is made
void setSunPinkLed() {
  updateSunPinkLed();
}

void updateAndDrawStars() {
  unsigned long now = millis();

// 1. Twinkling + slowly drifting stars
  for (int i = 0; i < NUM_STARS; i++) {
// Very subtle lateral drift (1 pixel every ~3 seconds)
    if ((now / 3200 + i) % 2 == 0 && (now % 3200) < 40) {
      starX[i] = (starX[i] + 1) % SCREEN_W;
    }

// Soft fade between gray (e.g., ~43% brightness) and bright white (100%)
float tw = 0.675f + 0.325f * sinf(now * starSpeed[i] + starPhase[i]);
uint8_t bVal = (uint8_t)constrain(starBaseBright[i] * tw, 110.0f, 255.0f);
uint16_t col = tft.color565(bVal, bVal, bVal);

    if (starY[i] < HORIZON_Y - 22) {
      spr.drawPixel(starX[i], starY[i], col);
    }
  }

 // 2. Occasionally trigger a shooting star in the upper atmosphere
  if (!shootingActive && now >= nextShootTime) {
    shootingActive = true;
    shootX = random(30, SCREEN_W - 60);
    shootY = random(4, 34);
    shootVx = random(22, 42) * 0.1f; // To Right
    shootVy = random(8, 18) * 0.1f;  // Lightly downward
    shootLife = 14;
    nextShootTime = now + random(10000, 15000);
  }

// 3. Draw a shooting star with a short tail (from white to gray)
  if (shootingActive) {
    for (int s = 0; s < 5; s++) {
      int tx = (int)(shootX - shootVx * s * 0.7f);
      int ty = (int)(shootY - shootVy * s * 0.7f);
      if (tx >= 0 && tx < SCREEN_W && ty >= 0 && ty < HORIZON_Y - 22) {
        uint8_t fade = (uint8_t)constrain(255 - s * 36, 110, 255);
        spr.drawPixel(tx, ty, tft.color565(fade, fade, fade));
      }
    }

    shootX += shootVx;
    shootY += shootVy;
    if (shootLife > 0) shootLife--;

    if (shootLife == 0 || shootX >= SCREEN_W || shootY >= HORIZON_Y - 22) {
      shootingActive = false;
    }
  }
}

// Draws sky gradient with dithering, stars, glow and striped retro-sun
void drawSkyAndSun() {
  const float r0 = 10.0f,  g0 = 6.0f,  b0 = 34.0f; // Top: deep midnight blue/purple
  const float r1 = 48.0f,  g1 = 12.0f, b1 = 78.0f; // Middle: synthwave indigo/purple
  const float r2 = 138.0f, g2 = 24.0f, b2 = 96.0f; // Horizon: warm magenta-pink

// 1. Air with 3-point smoothstep + Bayer dithering
  for (int y = 0; y <= HORIZON_Y; y++) {
    float pos = (float)y / (float)HORIZON_Y;
    float rBase, gBase, bBase;

    if (pos < 0.58f) {
      float t = smoothstep(pos / 0.58f);
      rBase = r0 + (r1 - r0) * t;
      gBase = g0 + (g1 - g0) * t;
      bBase = b0 + (b1 - b0) * t;
    } else {
      float t = smoothstep((pos - 0.58f) / 0.42f);
      rBase = r1 + (r2 - r1) * t;
      gBase = g1 + (g2 - g1) * t;
      bBase = b1 + (b2 - b1) * t;
    }

    for (int x = 0; x < SCREEN_W; x++) {
      float d = bayerDither(x, y) * 6.0f;
      uint8_t r = (uint8_t)constrain(rBase + d, 0.0f, 255.0f);
      uint8_t g = (uint8_t)constrain(gBase + d, 0.0f, 255.0f);
      uint8_t b = (uint8_t)constrain(bBase + d, 0.0f, 255.0f);
      spr.drawPixel(x, y, tft.color565(r, g, b));
    }
  }

// 2. Stars in the upper part of the sky
updateAndDrawStars();

// 3. Soft glow behind the sun
  int sunX = SCREEN_W / 2;
  int sunY = HORIZON_Y - 12;
  int sunR = 46;
  int glowR = 66;

  for (int dy = -glowR; dy <= glowR; dy++) {
    int py = sunY + dy;
    if (py < 0 || py > HORIZON_Y) continue;

    for (int dx = -glowR; dx <= glowR; dx++) {
      int px = sunX + dx;
      if (px < 0 || px >= SCREEN_W) continue;

      float dist = sqrtf((float)(dx * dx + dy * dy));
      if (dist > sunR && dist < glowR) {
        float glowStrength = 1.0f - smoothstep((dist - sunR) / (glowR - sunR));
        glowStrength *= 0.35f;

        uint16_t bgCol = spr.readPixel(px, py);
        uint8_t bgR = ((bgCol >> 11) & 0x1F) << 3;
        uint8_t bgG = ((bgCol >> 5)  & 0x3F) << 2;
        uint8_t bgB = ( bgCol        & 0x1F) << 3;

        float d = bayerDither(px, py) * 5.0f;
        uint8_t r = (uint8_t)constrain(bgR + (255.0f - bgR) * glowStrength + d, 0.0f, 255.0f);
        uint8_t g = (uint8_t)constrain(bgG + (80.0f  - bgG) * glowStrength + d, 0.0f, 255.0f);
        uint8_t b = (uint8_t)constrain(bgB + (140.0f - bgB) * glowStrength + d, 0.0f, 255.0f);
        spr.drawPixel(px, py, tft.color565(r, g, b));
      }
    }
  }

// 4. The Retro Sun with horizontal stripes
  for (int dy = -sunR; dy <= sunR; dy++) {
    int py = sunY + dy;
    if (py < 0 || py > HORIZON_Y) continue;

    if (dy > 4) {
      int stripePhase = (dy - 4) % 7;
      int cutThickness = (dy - 4) / 11 + 1;
      if (stripePhase < cutThickness) continue;
    }

int halfWidth = (int)sqrtf((float)(sunR * sunR - dy * dy));
    float u = (float)(dy + sunR) / (2.0f * sunR); // 0.0 at the top, 1.0 at the bottom
    u = constrain(u, 0.0f, 1.0f);

    // Top section (u close to 0) -> t low -> warm orange/yellow
    // Bottom section (u larger) -> t approaching 1 -> pink (R=255, G=0, B=120)
    // Lower the 0.45f value (e.g., to 0.30f) to make the pink even more prominent
    float t = smoothstep(u / 0.65f);

    uint8_t r = 255;
    uint8_t g = (uint8_t)((1.0f - t) * 215.0f);
    uint8_t b = (uint8_t)(t * 120.0f);

    spr.drawFastHLine(sunX - halfWidth, py, halfWidth * 2, tft.color565(r, g, b));
  }
}

// Projects a 3D point onto 2D screen coordinates
Point2D project3D(float x, float y, float z) {
  if (z < 1.0f) z = 1.0f;
  float scale = FOV / z;
  Point2D p;
  p.x = (int16_t)(SCREEN_W / 2 + x * scale);
  p.y = (int16_t)(HORIZON_Y + (28.0f - y) * scale);
  return p;
}

// Color of grid lines based on distance
uint16_t getDepthColor(float z) {
  float maxZ = (ROWS - 1) * Z_STEP;
  float factor = 1.0f - constrain(z / maxZ, 0.0f, 1.0f);
  uint8_t r = (uint8_t)(factor * 20);
  uint8_t g = 90 + (uint8_t)(factor * 165);
  uint8_t b = 140 + (uint8_t)(factor * 115);
  return tft.color565(r, g, b);
}

// Keeps track of time when no NTP sync is active
void updateFallbackTime() {
  unsigned long now = millis();
  while (now - lastSecondTick >= 1000) {
    lastSecondTick += 1000;
    fallbackSecond++;
    if (fallbackSecond >= 60) {
      fallbackSecond = 0;
      fallbackMinute++;
      if (fallbackMinute >= 60) {
        fallbackMinute = 0;
        fallbackHour = (fallbackHour + 1) % 24;
      }
    }
  }
}

// Draws HH:MM:SS with a 2px neon-pink outline and a light-blue interior, positioned at the bottom center
void drawRetroClock() {
  int hour = fallbackHour;
  int minute = fallbackMinute;
  int second = fallbackSecond;

  if (timeSynced) {
    struct tm timeinfo;
    if (getLocalTime(&timeinfo, 5)) {
      hour = timeinfo.tm_hour;
      minute = timeinfo.tm_min;
      second = timeinfo.tm_sec;
    }
  } else {
    updateFallbackTime();
  }

  char timeStr[9];
  snprintf(timeStr, sizeof(timeStr), "%02d:%02d:%02d", hour, minute, second);

  spr.setTextDatum(MC_DATUM);
  spr.setTextSize(4);

  int textH = spr.fontHeight();
  const int bottomMargin = 2; // 2px from bottom
  const int outlinePx = 2;    // 2px pink outline
  const int outerBlackPx = outlinePx + 1; // 1px black outline around the pink (3px in total)

  int centerX = SCREEN_W / 2;
  int centerY = SCREEN_H - bottomMargin - outerBlackPx - (textH / 2) - 10;

// 1. 1px black outer border around the pink outline
  spr.setTextColor(TFT_BLACK);
  for (int dy = -outerBlackPx; dy <= outerBlackPx; dy++) {
    for (int dx = -outerBlackPx; dx <= outerBlackPx; dx++) {
      int dist = max(abs(dx), abs(dy));
      if (dist != outerBlackPx) continue;
      if (abs(dx) == outerBlackPx && abs(dy) == outerBlackPx) continue;
      spr.drawString(timeStr, centerX + dx, centerY + dy);
    }
  }

  // 2. 2px neon-pink outline
  spr.setTextColor(0xF810);
  for (int dy = -outlinePx; dy <= outlinePx; dy++) {
    for (int dx = -outlinePx; dx <= outlinePx; dx++) {
      if (dx == 0 && dy == 0) continue;
      if (abs(dx) == outlinePx && abs(dy) == outlinePx) continue;
      spr.drawString(timeStr, centerX + dx, centerY + dy);
    }
  }

// 3. Light blue (cyan) numbers in the center
  spr.setTextColor(0x06DA);
  spr.drawString(timeStr, centerX, centerY);
}

void setup() {
// Turn on backlight (CYD uses GPIO 21)
  pinMode(21, OUTPUT);
  digitalWrite(21, HIGH);

  tft.init();
  tft.setRotation(1); // Landscape (320x240)
  tft.fillScreen(TFT_BLACK);

// Create a full-screen sprite
  spr.setColorDepth(16);
  if (!spr.createSprite(SCREEN_W, SCREEN_H)) {
    spr.setColorDepth(8);
    spr.createSprite(SCREEN_W, SCREEN_H);
  }

  randomSeed(analogRead(34));

for (int i = 0; i < NUM_STARS; i++) {
    starX[i] = random(0, SCREEN_W);
    starY[i] = random(2, HORIZON_Y - 24);
    starBaseBright[i] = random(110, 255);
    starPhase[i] = random(0, 628) * 0.01f;       // 0.0 .. 6.28 rad
    starSpeed[i] = random(2, 8) * 0.001f;        // Twinkelspeed
    starCol[i] = tft.color565(starBaseBright[i], starBaseBright[i], 255);
  }
  nextShootTime = millis() + random(3500, 9000);

  for (int r = 0; r < ROWS; r++) {
    generateRow(r);
  }

// Retrieve NTP time if WiFi is configured
  configTzTime(TZ_INFO, "pool.ntp.org", "nl.pool.ntp.org");

  if (strlen(WIFI_SSID) > 0) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);

    unsigned long startAttempt = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - startAttempt < 6000) {
      delay(200);
    }

    if (WiFi.status() == WL_CONNECTED) {
      struct tm timeinfo;
      if (getLocalTime(&timeinfo, 4000)) {
        timeSynced = true;
      }
    }

    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
  }

  lastSecondTick = millis();

  ledcAttach(LED_R, 5000, 8);
  ledcAttach(LED_G, 5000, 8);
  ledcAttach(LED_B, 5000, 8);
  setSunPinkLed();
}

void loop() {
// 1. Move forward and slide onto the terrain
  zOffset += speed;
  if (zOffset >= Z_STEP) {
    zOffset -= Z_STEP;
    for (int r = 0; r < ROWS - 1; r++) {
      for (int c = 0; c < COLS; c++) {
        terrain[r][c] = terrain[r + 1][c];
      }
    }
    generateRow(ROWS - 1);
  }

// 2. Draw background (sky, stars, glow, sun) and foreground/ground
  drawSkyAndSun();
  spr.fillRect(0, HORIZON_Y + 1, SCREEN_W, SCREEN_H - HORIZON_Y, TFT_BLACK);

// 3. Calculate 2D projections of the grid
  Point2D proj[ROWS][COLS];
  float spacingX = 24.0f;

  for (int r = 0; r < ROWS; r++) {
    float z = (r * Z_STEP) - zOffset + 12.0f;
    for (int c = 0; c < COLS; c++) {
      float x = (c - (COLS / 2)) * spacingX;
      float y = terrain[r][c];
      proj[r][c] = project3D(x, y, z);
    }
  }

// 4. Draw from back to front (Painter's Algorithm)
  for (int r = ROWS - 2; r >= 0; r--) {
    float z = (r * Z_STEP) - zOffset + 12.0f;
    uint16_t lineCol = getDepthColor(z);

    for (int c = 0; c < COLS - 1; c++) {
      Point2D p1 = proj[r][c];
      Point2D p2 = proj[r][c + 1];
      Point2D p3 = proj[r + 1][c + 1];
      Point2D p4 = proj[r + 1][c];

      if ((p1.x < 0 && p2.x < 0 && p3.x < 0 && p4.x < 0) ||
          (p1.x >= SCREEN_W && p2.x >= SCREEN_W && p3.x >= SCREEN_W && p4.x >= SCREEN_W)) {
        continue;
      }

      spr.fillTriangle(p1.x, p1.y, p2.x, p2.y, p3.x, p3.y, COL_MOUNTAIN);
      spr.fillTriangle(p1.x, p1.y, p3.x, p3.y, p4.x, p4.y, COL_MOUNTAIN);

      spr.drawLine(p4.x, p4.y, p3.x, p3.y, lineCol);
      spr.drawLine(p1.x, p1.y, p4.x, p4.y, lineCol);

      if (c == COLS - 2) {
        spr.drawLine(p2.x, p2.y, p3.x, p3.y, lineCol);
      }

      int center = COLS / 2;
      if (abs(c - center) >= 2 || abs((c + 1) - center) >= 2) {
        spr.drawLine(p1.x, p1.y, p3.x, p3.y, lineCol);
      }
    }
  }

// 5. Draw the clock over the image, push to the screen, and update the RGB LED
  drawRetroClock();
  spr.pushSprite(0, 0);
  updateSunPinkLed();
}
