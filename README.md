```
# 🌆 ESP32 Synthwave Clock & 3D Terrain Visualizer

![Platform](https://img.shields.io/badge/Platform-ESP32-blue?style=flat-square&logo=espressif)
![Display](https://img.shields.io/badge/Display-ILI9341%20(320x240)-purple?style=flat-square)
![Library](https://img.shields.io/badge/Library-TFT__eSPI-orange?style=flat-square)
![Style](https://img.shields.io/badge/Aesthetic-Synthwave%20%2F%20Outrun-ff007f?style=flat-square)

A retro-futuristic **Synthwave / Outrun clock and 3D terrain visualizer** built for the **ESP32-2432S028** (commonly known as the *Cheap Yellow Display* / CYD). It combines a real-time 3D wireframe landscape, a dithered sunset, shooting stars, and a neon-outlined digital clock with automatic NTP time sync and a pulsing RGB LED.

---

## 📑 Table of Contents

- [✨ Features](#-features)
- [🛠️ Hardware & Requirements](#️-hardware--requirements)
- [📐 Layout & Rendering Architecture](#-layout--rendering-architecture)
- [⚙️ Installation & Configuration](#️-installation--configuration)
- [🎛️ Customization Options](#️-customization-options)

---

## ✨ Features

- **Real-Time 3D Wireframe Terrain:** Procedurally generated mountain ranges flanking a central valley, smoothly projected with perspective and depth-based cyan shading.
- **Synthwave Sky & Retro Sun:**
  - 3-point `smoothstep` color gradient (midnight blue → indigo → magenta) with **2x2 Bayer dithering** to reduce 16-bit color banding on the TFT panel.
  - Striped retro sun with a soft glow around the horizon.
- **Dynamic Starfield:** 65 twinkling stars with subtle lateral drift and occasional shooting stars with fading trails.
- **Neon Digital Clock (`HH:MM:SS`):** Features a cyan fill, a 2px neon-pink outline, and a 1px black outer border for high contrast over the 3D grid.
- **WiFi NTP & Offline Fallback:** Syncs automatically with `pool.ntp.org` (including Dutch daylight saving / standard time `CET-1CEST`) and turns off the WiFi radio afterward to save power and reduce heat. Without WiFi, the clock runs from a configurable fallback time.
- **Ambient RGB LED:** The built-in RGB LED smoothly fades in synthwave magenta to match the evening glow.

---

## 🛠️ Hardware & Requirements

| Component | Specification |
| :--- | :--- |
| **Microcontroller / Display** | ESP32-2432S028 (Cheap Yellow Display, 2.8" 320×240 TFT) |
| **Display Driver** | ILI9341 (over SPI) |
| **Backlight Pin** | `GPIO 21` |
| **Built-in RGB LED** | Red: `GPIO 4`, Green: `GPIO 16`, Blue: `GPIO 17` (Active-Low) |

> [!NOTE]
> Using a different ESP32 board with a separate ILI9341 display? Update the `LED_R`, `LED_G`, `LED_B`, and backlight (`21`) pins in the sketch to match your wiring.

---

## 📐 Layout & Rendering Architecture

All graphics are rendered first into a full-screen `TFT_eSprite` (`320 × 240` pixels in 16-bit color, with 8-bit fallback) before pushing the complete frame to the display. This prevents screen tearing and flicker.

### Screen Coordinates & Layout (`320 × 240`)

```text
(0,0) ─────────────────────────────────────────────────────── (319,0)
  │  *      .   *    Starfield (y: 2 .. HORIZON_Y - 24)   *     │
  │        .          *         .-"""-.         *                │
  │   *         .              /  Sun  \    *       .            │
  │                           |=========|                        │
(0,108) ──────────────────────|=========|─────────────────── (319,108)  <-- HORIZON_Y
  │      /\      /\           '---------'         /\      /\     │
  │     /  \    /  \      3D Wireframe Grid      /  \    /  \    │
  │    /    \  /    \   (Painter's Algorithm)   /    \  /    \   │
  │   /      \/      \    ┌───────────────┐    /      \/      \  │
  │  /                \   │   21:45:00    │   /                \ │
  │ /                  \  └───────────────┘  /                  \│
(0,239) ───────────────────────────────────────────────────── (319,239)

```

### Frame Rendering Order (`loop()`)

1. **Sky Gradient (`y = 0` to `108`):** Computes the vertical color gradient per scanline and applies 2x2 Bayer dithering.
2. **Stars & Shooting Stars:** Draws twinkling stars and active shooting stars above the horizon (`y < HORIZON_Y - 22`).
3. **Sun & Glow:** Renders a radial glow (`glowR = 66`) and the striped sun (`sunR = 46`, centered at `x = 160, y = 96`).
4. **3D Terrain & Grid (`y = 109` to `239`):**
* Projects a grid of `14` rows deep by `17` columns wide into 2D screen coordinates using:

$$\text{scale} = \frac{\text{FOV}}{z}, \quad x_{2D} = 160 + x \cdot \text{scale}, \quad y_{2D} = 108 + (28 - y) \cdot \text{scale}$$


* Draws back-to-front (*Painter's Algorithm*) filled dark mountain quads (`COL_MOUNTAIN`) with cyan grid lines that brighten closer to the camera.


5. **Retro Clock Overlay:** Draws the time centered near the bottom (`centerY = 240 - 2 - 3 - (textH / 2) - 10`) in three passes:
* Black outer border (`3px` radius)
* Neon-pink outline (`2px` radius, color `0xF810`)
* Cyan interior text (`0x06DA`, text size `4`)



---

## ⚙️ Installation & Configuration

### 1. Required Libraries

Install via the Arduino IDE Library Manager or PlatformIO:

* **TFT_eSPI** by Bodmer

> [!IMPORTANT]
> **Configuring `TFT_eSPI` for the ESP32-2432S028 (CYD):**
> Make sure your `User_Setup.h` inside the `TFT_eSPI` library folder matches the CYD pinout.

```cpp
#define ILI9341_2_DRIVER
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_BL   21

#define SPI_FREQUENCY  55000000
#define SPI_READ_FREQUENCY  20000000

```

### 2. WiFi & Timezone Setup

Open the sketch and update the configuration constants near the top:

```cpp
const char* WIFI_SSID = "YOUR_SSID";       // Leave empty ("") for direct offline mode
const char* WIFI_PASS = "YOUR_PASSWORD";
const char* TZ_INFO   = "CET-1CEST,M3.5.0,M10.5.0/3"; // Default: Netherlands / Central Europe

```

---

## 🎛️ Customization Options

| Parameter | Default | Effect |
| --- | --- | --- |
| `speed` | `4.85f` | Forward movement speed over the 3D grid |
| `FOV` | `155.0f` | Field of view / perspective depth of the 3D projection |
| `NUM_STARS` | `65` | Number of stars in the night sky |
| `LED_ACTIVE_LOW` | `true` | Set to `false` if your board's RGB LED uses active-high logic |
| `fallbackHour / Minute` | `21` / `45` | Starting time when WiFi is disabled or unavailable |

> [!TIP]
> Want more pink in the setting sun? Lower the `0.65f` divisor in `drawSkyAndSun()` (`float t = smoothstep(u / 0.65f);`) to a value such as `0.40f`.

```

```
