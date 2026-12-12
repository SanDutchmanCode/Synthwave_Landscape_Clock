<div align="center">
🌴 ESP32 CYD Synthwave 3D Klok
Een retro jaren '80 Synthwave / Outrun 3D-landschapsklok voor de ESP32-2432S028 (Cheap Yellow Display)
![Platform](https://img.shields.io/badge/Platform-ESP32-blue?style=for-the-badge&logo=espressif)
![Display](https://img.shields.io/badge/Display-ILI9341%20320x240-ff0084?style=for-the-badge)
![Framework](https://img.shields.io/badge/Framework-Arduino%20C++-00979D?style=for-the-badge&logo=arduino)
![Style](https://img.shields.io/badge/Theme-Synthwave%2080s-9b59b6?style=for-the-badge)
Functies • Layout & Rendering • Hardware • Installatie • Configuratie • Kleurenpalet
</div>
---
📖 Over dit project
Dit project transformeert een ESP32-2432S028 in een geanimeerde retro-futuristische bureauklok. Met behulp van dubbele buffering (`TFT_eSprite`) rendert de ESP32 een vloeiend 3D-wireframe landschap met een ondergaande zon, twinkelende sterrenhemel, vallende sterren en een neon-klok. De ingebouwde RGB-LED op de achterzijde zorgt tegelijkertijd voor een ademende magenta sfeerverlichting.
---
✨ Functies
Vloeiende 3D-wereld: Procedureel gegenereerd wireframe-landschap met een centrale vallei en omliggende bergketens, gerenderd via het Painter's Algorithm voor correcte diepte.
Retro Zon & Dithered Lucht: 3-punts kleurovergang met $2 \times 2$ Bayer-dithering om kleurbanden (color banding) op het 16-bits scherm te voorkomen, inclusief een horizontaal gestreepte zon met gloed.
Dynamische Sterrenhemel: 65 subtiel bewegende en twinkelende sterren met af en toe een vallende ster aan de horizon.
NTP Tijd & Offline Fallback: Synchroniseert automatisch de actuele tijd via WiFi (inclusief automatische zomer-/wintertijd via POSIX) en schakelt daarna WiFi uit om stroom en warmte te besparen.
Neon Retro Klok: Strakke `HH:MM:SS`-weergave met een cyaankleurige kern, een 2px neon-roze rand en een zwarte schaduwrand voor optimale leesbaarheid.
Ambiance RGB LED: De ingebouwde RGB-LED pulseert langzaam in een warme synthwave-magenta tint.
---
📐 Layout & Rendering Architectuur
De weergave gebruikt een Landscape-oriëntatie ($320 \times 240\text{ px}$) en wordt per frame volledig opgebouwd in het RAM-geheugen via een 16-bits sprite (`spr`) om flikkeringen (screen tearing) te voorkomen.
Schermopbouw (ASCII Blueprint)
```text
(0,0) ────────────────────────────────────────────────────────── (319,0)
│  *        ✦          *         .           *        ✦            │
│      .          *         (Vallende ster)       .          *     │  Y: 0..84
│  *        .           _.-""""-._          *          .           │  (Sterrenzone)
│                     .'          '.                               │
│                    /   RETRO SUN  \         (Zon: X=160, Y=96)   │
│                   |================|        (Straal: 46px)       │
(0,108) ════════════|════════════════|════════════════════════ (319,108) ← HORIZON_Y
│   /\      /\      |================|      /\      /\             │
│  /  \    /  \     /                \     /  \    /  \            │  Y: 109..239
│ /    \  /    \   /   3D WIREFRAME   \   /    \  /    \           │  (3D Grid +
│/      \/      \ /    VALLEI & BERG   \ /      \/      \          │   Perspectief)
│                ╔══════════════════════╗                          │
│                ║      21:45:00        ║  ← Klok (Gecentreerd,    │
│                ╚══════════════════════╝     Y ≈ 209)             │
(0,239) ──────────────────────────────────────────────────────── (319,239)
```
Render-volgorde (Laagsgewijze opbouw in `loop()`)
Elke frame doorloopt 5 vaste stappen van achter naar voren:
Laag	Functie	Coördinaten & Logica
1. Lucht & Dithering	`drawSkyAndSun()`	`Y = 0` t/m `108` (`HORIZON_Y`). 3-punts verloop met $2 \times 2$ Bayer-dithering.
2. Sterren & Meteoor	`updateAndDrawStars()`	Begrensd tot `Y < HORIZON_Y - 22` (`Y < 86`) zodat sterren niet door de zon heen schijnen.
3. Zon & Gloed	`drawSkyAndSun()`	Middelpunt op `(160, 96)` (`HORIZON_Y - 12`), straal `46px`, gloed `66px`. Onderzijde geknipt op `Y = 108`.
4. 3D Grid & Bergen	`project3D()` + Painter's Algo	`Y = 109` t/m `239`. Raster van `17 kolom × 14 rijen` (`COLS × ROWS`). Wordt van achter (`r = 12`) naar voren (`r = 0`) getekend met gevulde driehoeken (`COL_MOUNTAIN`) en cyaan wireframe-lijnen.
5. Neon Klok	`drawRetroClock()`	Horizontaal gecentreerd (`X = 160`), verticaal onderaan (`Y = 240 - 2 - 3 - (textH/2) - 10`). Opgebouwd uit 3 lagen: zwarte buitenrand (`3px`), neon-roze rand (`2px`) en cyaan kern.
3D-naar-2D Projectieformule
De projectie van de 3D-coördinaten $(x, y, z)$ naar 2D-schermpixels $(p_x, p_y)$ gebruikt een vast gezichtsveld (`FOV = 155.0f`):
$$p_x = \frac{\text{SCREEN_W}}{2} + x \cdot \frac{\text{FOV}}{z}$$
$$p_y = \text{HORIZON_Y} + (28.0 - y) \cdot \frac{\text{FOV}}{z}$$
---
🛠️ Benodigde Hardware
Component	Specificatie
Microcontroller & Scherm	ESP32-2432S028R (Cheap Yellow Display / CYD) — 2.8" TFT 320x240 (ILI9341)
Voeding / Data	Micro-USB of USB-C kabel (afhankelijk van jouw board-revisie)
---
🚀 Installatie & Setup
1. Vereiste Bibliotheken
Zorg ervoor dat je de volgende zaken hebt geïnstalleerd in de Arduino IDE (of PlatformIO):
ESP32 Board Package (`v3.0.0` of hoger vereist vanwege `ledcAttach`)
TFT_eSPI door Bodmer
> [!IMPORTANT]
> Voor de ESP32-2432S028 moet het `User_Setup.h`-bestand van de `TFT_eSPI`-bibliotheek correct zijn geconfigureerd voor de ILI9341-driver en de specifieke SPI-pinnen van het bord.
<details>
<summary><b>📄 Bekijk aanbevolen <code>User_Setup.h</code> configuratie (klik om uit te klappen)</b></summary>
```cpp
#define ILI9341_2_DRIVER     // Of ILI9341_DRIVER afhankelijk van je paneel
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1
#define TFT_BL   21          // Wordt in de sketch automatisch hoog gezet

#define SPI_FREQUENCY  40000000
```
</details>
2. Flashen
Clone deze repository of kopieer de `.ino`-code naar een nieuwe Arduino sketch.
Selecteer in de Arduino IDE bij Tools > Board het ESP32 Dev Module.
Pas bovenaan in de code je WiFi-gegevens aan (zie Configuratie).
Klik op Upload om de code naar het bord te schrijven.
---
⚙️ Configuratie
Bovenaan in de sketch kun je eenvoudig het gedrag van de klok en animatie aanpassen:
WiFi & Tijdzone
```cpp
const char* WIFI_SSID = "YOUR_SSID";
const char* WIFI_PASS = "YOUR_PASSWORD";
const char* TZ_INFO   = "CET-1CEST,M3.5.0,M10.5.0/3"; // Nederlandse tijdzone (NL)
```
> [!TIP]
> Laat `WIFI_SSID` leeg (`""`) als je de klok zonder WiFi gebruikt. Het bord slaat de verbindingspoging dan direct over en start zonder vertraging op in offline modus.
Offline Fallback Tijd
Als er geen WiFi beschikbaar is, telt de klok automatisch door vanaf deze ingestelde starttijd:
```cpp
int fallbackHour   = 21;
int fallbackMinute = 45;
int fallbackSecond = 0;
```
RGB LED Logica & 3D-instellingen
```cpp
#define LED_ACTIVE_LOW true // Zet op false als jouw CYD-revisie active-high logica gebruikt

float speed = 4.85f;        // Vliegsnelheid over het 3D-landschap
#define FOV 155.0f          // Gezichtsveld / dieptewerking van het raster
```
---
🎨 Kleurenpalet
Element	Beschrijving	RGB565	Hex / Preview
Bergen (vulling)	Zeer donkerblauw / zwart	`0x0008`	`#000042`
Klok (kern)	Lichtblauw / cyaan	`0x06DA`	`#00DBD6`
Klok (rand)	Neon-roze	`0xF810`	`#FF0084`
Gridlijnen	Dynamisch cyaan-blauw verloop op basis van diepte	Variabel	Berekend in `getDepthColor()`
