# 🌆 ESP32 Synthwave Clock & 3D Terrain Visualizer

**A retro-futuristic synthwave landscape, procedural 3D terrain animation and neon digital clock — powered by an ESP32.**

![Platform](https://img.shields.io/badge/Platform-ESP32-blue?style=flat-square&logo=espressif)
![Display](https://img.shields.io/badge/Display-ILI9341%20%7C%20320x240-purple?style=flat-square)
![Framework](https://img.shields.io/badge/Framework-Arduino-00979D?style=flat-square&logo=arduino)
![Graphics](https://img.shields.io/badge/Graphics-TFT__eSPI-orange?style=flat-square)
![WiFi](https://img.shields.io/badge/Time-NTP%20%7C%20Offline-green?style=flat-square)
![Style](https://img.shields.io/badge/Style-Synthwave%20%2F%20Retrowave-ff4da6?style=flat-square)

---

## 🌌 About the Project

This project transforms an ESP32 Cheap Yellow Display (CYD) into a miniature retro-futuristic world.

A procedurally generated 3D mountain landscape continuously moves towards the viewer, beneath a colorful synthwave sky. Above the horizon, a striped retro sun glows against a gradient atmosphere filled with animated stars and occasional shooting stars.

At the bottom of the display, a neon digital clock shows the current time.

The experience is completed by the onboard RGB LED, which produces a slowly pulsing synthwave-magenta glow synchronized with the visual atmosphere.

The result is a combination of a functional digital clock and a continuously animated piece of retro-futuristic digital art.

## ✨ Features

### 🏔️ Procedural 3D Terrain

- Dynamically generated mountain landscape.
- Central valley with elevated mountain ranges on both sides.
- Randomized terrain elevation for continuously changing scenery.
- Perspective projection using a virtual 3D coordinate system.
- Continuous forward movement through the landscape.
- Depth-dependent grid colors.
- Dark mountain surfaces with luminous cyan/blue wireframe lines.
- Painter's algorithm for drawing terrain from back to front.

### 🌅 Synthwave Sky & Retro Sun

- Three-stage atmospheric gradient:
  - Deep midnight blue.
  - Synthwave indigo.
  - Warm magenta horizon.
- Smoothstep interpolation for natural color transitions.
- 2x2 Bayer dithering to reduce visible color banding.
- Large retro sun with horizontal cut-out stripes.
- Orange/yellow upper section transitioning into pink.
- Soft atmospheric glow surrounding the sun.

### ⭐ Animated Starfield

- 65 individually animated stars.
- Independent twinkle phases and animation speeds.
- Subtle brightness variations.
- Slow horizontal star drift.
- Randomly appearing shooting stars.
- Shooting star trails with fading brightness.

### 🕒 Neon Digital Clock

- Large HH:MM:SS digital clock.
- Automatic time synchronization through NTP.
- Dutch CET/CEST timezone support.
- Offline fallback clock when WiFi is unavailable.
- Automatic transition between synchronized and fallback operation.
- Cyan clock characters.
- Neon-pink outline.
- Additional black outer border for contrast.

### 💡 RGB LED Atmosphere

The onboard RGB LED provides an additional ambient lighting effect.

- Synthwave-magenta color.
- Smooth brightness transitions.
- Independent red, green and blue channel control.
- Active-low LED support.
- Continuously animated glow.

The LED effect is generated using a sine wave combined with smoothstep interpolation.

## 🖥️ Hardware

**Target hardware:**

- ESP32-2432S028 Cheap Yellow Display (CYD).
- 2.8-inch TFT touchscreen.
- 320 × 240 display resolution.
- ILI9341 display controller.
- Onboard RGB LED.
- WiFi connectivity for NTP synchronization.

No external hardware is required.

## 📚 Required Libraries

Install the following libraries through the Arduino IDE Library Manager:

| Library | Purpose |
|---|---|
| TFT_eSPI | Display rendering and sprite graphics |
| SPI | Hardware communication |
| WiFi | Wireless connectivity |
| time.h | Time synchronization and formatting |

The ESP32 Arduino Core must support the LEDC API used by this project.

## ⚙️ Configuration

### WiFi Settings

Edit these values in the source code:

```cpp
const char* WIFI_SSID = "YOUR_WIFI_NAME";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";
const char* TZ_INFO   = "CET-1CEST,M3.5.0,M10.5.0/3";
```

If you want to run the clock without WiFi, leave the SSID empty:

```cpp
const char* WIFI_SSID = "";
const char* WIFI_PASS = "";
```

The clock will then use its internal fallback timer.

### Offline Clock

Set the initial fallback time:

```cpp
int fallbackHour   = 21;
int fallbackMinute = 45;
int fallbackSecond = 0;
```

When NTP synchronization is unavailable, the clock continues counting using `millis()`.

### Terrain Parameters

The landscape can be adjusted using these parameters:

```cpp
#define COLS 17
#define ROWS 14

#define Z_STEP 18.0f
#define FOV    155.0f

float speed = 4.85f;
```

| Parameter | Description |
|---|---|
| COLS | Number of terrain columns |
| ROWS | Number of terrain depth rows |
| Z_STEP | Distance between terrain rows |
| FOV | Perspective strength |
| speed | Forward terrain movement speed |

### Starfield

```cpp
#define NUM_STARS 65
```

Increase or decrease the number of stars to change the density of the night sky.

### RGB LED

The default configuration uses:

```cpp
#define LED_R 4
#define LED_G 16
#define LED_B 17

#define LED_ACTIVE_LOW true
```

Adjust the pin assignments and LED polarity if your CYD revision uses different wiring.

## 🎨 Graphics & Rendering Techniques

Several techniques are combined to create the visual effect:

**1. Perspective Projection**

3D terrain coordinates are converted into 2D screen coordinates using a perspective projection function.

**2. Procedural Generation**

Each new terrain row is generated using randomized elevation values, producing an endless changing landscape.

**3. Painter's Algorithm**

Terrain polygons are rendered from the distant rows towards the viewer to maintain the correct visual layering.

**4. Color Interpolation**

Smoothstep interpolation creates gradual atmospheric transitions and the changing colors of the retro sun.

**5. Ordered Dithering**

A small Bayer matrix introduces subtle variations in the sky gradient to reduce color banding on the 16-bit display.

**6. Sprite Rendering**

The complete scene is rendered into an off-screen TFT sprite before being transferred to the display.

This helps prevent visible flickering during animation.

## 🚀 Installation

1. Install the ESP32 board package in Arduino IDE.
2. Install TFT_eSPI.
3. Configure TFT_eSPI for your CYD display.
4. Open the `.ino` project.
5. Configure your WiFi credentials or enable offline mode.
6. Select the appropriate ESP32 board.
7. Compile and upload.

**Display configuration:** The project is designed for a 320 × 240 landscape display using:

```cpp
tft.setRotation(1);
```

## 🔧 Technical Notes

- Designed around the ESP32-2432S028.
- Uses 16-bit RGB565 graphics.
- Uses a full-screen sprite for rendering.
- Uses floating-point calculations for terrain projection.
- Uses `millis()` for animation timing.
- Uses NTP for automatic clock synchronization.
- Uses ESP32 LEDC PWM for RGB LED brightness control.
- WiFi is disabled after the initial synchronization attempt to reduce unnecessary wireless activity.

## 🔮 Project Philosophy

This project is about turning a small embedded display into something more than a conventional clock.

It combines procedural graphics, mathematical perspective projection, atmospheric lighting and retro aesthetics into a self-contained digital installation.

No external computer, graphics engine or dedicated GPU is needed.

Just an ESP32, a small display and a little bit of mathematics.

**Keep moving. Keep glowing. Stay synthwave.** 🌆

---

*Created for the ESP32 Cheap Yellow Display (CYD) by SanDutchmanCode.*
