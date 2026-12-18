# Flex Box

A small desk display that shows the current market price of a Pokémon trading card. You pick a card on your phone and send it to the device over Bluetooth. The ESP32-S3 fetches the price over Wi-Fi and draws it on a four-color e-paper screen, where it stays visible even with the panel powered down.

```
┌──────────────────────────────────┐
│  Card name                       │   black text
│  Set / episode                   │   on a yellow
│  PSA 7                           │   (Pikachu-themed)
│  $xx.xx                          │   background, price in red
└──────────────────────────────────┘
   Waveshare 2.13" e-paper, 250 × 122 pixels
```

## Highlights

- **Embedded C++ on a dual-core ESP32-S3**, running Wi-Fi, Bluetooth Low Energy, HTTPS and an e-paper display together on one chip.
- **A hardware bring-up bug I tracked down to the panel's revision number.** A popular display library hung forever on power-on. I instrumented the wait loop and checked the ribbon cable, which showed the panel was a newer V2 revision that needs a different startup sequence. The [e-paper section below](#3-oled-to-e-paper-july-2026) walks through it.
- **Five iterations since February 2026**, from a single 440-line OLED sketch to a modular codebase with a hardened network layer and a reproducible build.
- **An honest list of [known issues](#known-issues-and-next-steps)**, each one diagnosed and written down with its planned fix.

## At a glance

| | |
|---|---|
| Microcontroller module | Espressif **ESP32-S3-WROOM-1-N16R8**, on a Lonely Binary ESP32-S3 N16R8 2.54 mm expansion board |
| Processor | Dual-core 32-bit **Xtensa LX7**, up to 240 MHz |
| Memory | 512 KB on-chip SRAM, **16 MB flash**, **8 MB octal PSRAM** (external RAM on an 8-bit-wide bus) |
| Radios | 2.4 GHz Wi-Fi (802.11 b/g/n) and Bluetooth 5 Low Energy, integrated antenna |
| Display | Waveshare 2.13" e-Paper HAT (G) **V2**: 250 × 122 pixels, black / white / yellow / red |
| Framework | Arduino core 3.3.11 on ESP-IDF 5.5.5 (Espressif's native framework, built on FreeRTOS), through the pioarduino PlatformIO platform |
| Language and tools | C++, PlatformIO, VS Code |
| Libraries | ArduinoJson 7, WiFiManager 2.0.17, Waveshare's reference driver (copied into `lib/`) |
| Backend | A small proxy on Google Cloud Run (separate repository) |

## How it works

```mermaid
flowchart LR
    Phone["Phone<br/>(Bluetooth Low Energy)"] -- "card ID, grader, grade" --> Device["Flex Box<br/>ESP32-S3"]
    Device -- "HTTPS GET + bearer token" --> Proxy["Price proxy<br/>Google Cloud Run"]
    Proxy -- "request" --> Upstream["Card price service<br/>(behind Cloudflare)"]
    Proxy -- "JSON: name, episode, price" --> Device
    Device -- "software SPI" --> Panel["e-paper panel"]
```

**Boot sequence** ([src/main.cpp](src/main.cpp)):

1. Load the last selected card from flash, using the ESP32's built-in key-value store (`Preferences`).
2. Start the e-paper panel and allocate a 7,750-byte frame buffer. Each pixel takes 2 bits (four colors), so a 122-pixel row packs into 31 bytes, times 250 rows.
3. Show "Welcome to Flex Box!".
4. Join Wi-Fi with WiFiManager. On first boot the device has no saved network, so it opens its own "Flex Box" hotspot with a setup page (styled in the same yellow) where you choose your home network.
5. Start a Bluetooth server named `Flex Box XXXX`, using part of the chip's factory-burned unique ID so two devices in the same room don't collide.
6. If a card is saved, fetch its price, draw it, and put the panel into hibernation.

**After boot**, `loop()` waits for the phone. The Bluetooth write handler runs on the Bluetooth stack's own task, so it only saves the new card and raises a flag. `loop()` sees the flag, makes the HTTPS request, wakes the panel, redraws and puts it back to sleep. Keeping slow network and display work out of the Bluetooth callback means the radio stack is never blocked.

### Bluetooth interface

| | |
|---|---|
| Service ID | `4fafc201-1fb5-459e-8fcc-c5c9c331914b` |
| Card characteristic ID | `beb5483e-36e1-4688-b7f5-ea07361b26a8` (write only) |
| Payload | `<card_id>\|<grading_company>\|<grade>`, e.g. `19395\|PSA\|7`, or `19395\|raw\|` for an ungraded card |

The device is meant to pair with a companion iOS app. Until then, any general-purpose Bluetooth Low Energy app (nRF Connect, for example) can write the payload by hand.

### Price request

```
GET <API_BASE><card_id>?grading_company=<company>&grade=<grade>
Authorization: Bearer <token>
```

`grade` is left off for raw cards. The proxy returns compact JSON with `name`, `episode` and `price`, which keeps parsing on the device small.

## Wiring

| Panel pin | ESP32-S3 |
|---|---|
| VCC | 3V3 |
| GND | GND |
| DIN (data in) | GPIO 13 |
| CLK (clock) | GPIO 14 |
| CS (chip select) | GPIO 15 |
| DC (data / command) | GPIO 16 |
| RST (reset) | GPIO 17 |
| BUSY | GPIO 18 |

These pins stay clear of everything the N16R8 module reserves: GPIO 35–37 (wired to the octal PSRAM), GPIO 19/20 (native USB), GPIO 43/44 (the USB-to-serial chip) and GPIO 48 (the onboard RGB LED).

## Project layout

```
src/
  main.cpp              boot sequence (setup) and the fetch-on-request loop
  API/Config.*          proxy base URL and bearer token
  BLE/BLE.*             Bluetooth server, write handler, advertising
  EPD/EPD.*             thin wrapper over the panel driver: init, display, sleep
  Globals/Globals.*     shared state: current card, fetch flag, saved settings, Bluetooth IDs
  HTTP/Client.*         builds the request URL and makes the HTTPS call
  HTTP/Response.*       checks the status code, parses the JSON, draws the card
  HTTP/Test.*           hard-coded test card for bench testing
  Image/Image.*         allocates and frees the frame buffer
  Paint/Paint.*         drawing helpers: clear to yellow, black text, red text
  WiFi/WiFi.*           WiFiManager setup with a themed setup page
  Old/                  the OLED-era sketch and early display tests, kept for reference
lib/WaveshareEPD/       Waveshare's V2 reference driver, copied in with pins remapped
ESP32-S3-Minimal-PCB-Requirements.md   draft spec for a custom battery-powered board
platformio.ini          build environment, commented line by line
```

## Building and flashing

1. Install VS Code with the PlatformIO extension. The first build downloads the pioarduino toolchain into a project-local `.pio-core/` folder.
2. Set `API_BASE` and `PROXY_BEARER` in [src/API/Config.cpp](src/API/Config.cpp).
3. Build and upload: `pio run -t upload`
4. Watch the serial log: `pio device monitor` (115200 baud). Crash backtraces are decoded into file and line numbers automatically.
5. On first boot, join the **Flex Box** Wi-Fi hotspot from your phone and choose your home network.
6. Send a card over Bluetooth using the payload format above.

> **Bench-testing note:** `setCardParamsForTesting()` is currently active in `setup()` and loads test card `19395 | PSA | 7` on every boot. Comment it out to use the card saved over Bluetooth.

## Iterations

### 1. OLED prototype (February – March 2026)

The first version was a single ~440-line sketch (kept at [src/Old/main.txt](src/Old/main.txt)) called **Card Flex**. It drove a 128 × 64 monochrome OLED through the U8g2 library over the ESP32's hardware SPI, and already had Wi-Fi setup, a Bluetooth write characteristic, the proxy call and JSON parsing. Later changes showed the card's episode (set) instead of its series and added adaptive font sizing so long names fit. This was the project's first pull request.

### 2. Rebrand and grading (May 2026)

Renamed to **Flex Box** everywhere it shows: Bluetooth name, Wi-Fi hotspot and storage namespace. The Bluetooth payload grew from just a card ID to `card_id|grading_company|grade`, all three values are saved to flash and passed to the proxy, and the screen gained a grade row such as "PSA 10". I also drafted [requirements for a custom circuit board](ESP32-S3-Minimal-PCB-Requirements.md): battery-powered, charging over USB-C, with a hardware on/off switch and the fewest possible pins.

### 3. OLED to e-paper (July 2026)

I moved to a Waveshare 2.13" four-color e-paper panel. It holds its image without power, which suits a screen that only changes when you pick a new card. This was the hardest stretch of the project.

**Symptom:** with the GxEPD2 library, the panel's BUSY line went low after the power-on command and never came back, so the firmware waited forever.

**What I tried, in order:**

1. **Compared reset timing to the manufacturer's reference code.** GxEPD2 held the reset line for 20 ms / 2 ms / 2 ms, while Waveshare's own driver holds it for 200 ms before and after the pulse. I matched Waveshare's timing. It was a real difference, but the panel still hung.
2. **Ported Waveshare's ESP32 driver.** Same hang.
3. **Instrumented the wait loop** to print the elapsed time once a second, without changing its logic. The output showed BUSY wasn't slow, it was stuck. That ruled out a weak power supply and pointed at a logic fault.
4. **Checked the hardware itself.** The ribbon cable was marked **V2**. GxEPD2's driver and the Waveshare driver I had ported were both written for **V1**.

**Root cause:** V1 initializes with about 20 register writes before powering on. V2's controller expects five steps: reset, wait, set resolution, one configuration command, power on. The extra V1 commands got past the first wait but left V2's charge pump half-configured, so it hung on the second wait indefinitely.

**Fix:** I dropped GxEPD2 and copied Waveshare's own **V2** reference driver into [lib/WaveshareEPD/](lib/WaveshareEPD/), changing only the pin numbers. I kept the wait-loop timing print in place, since it's harmless and tells "slow" from "stuck" at a glance if the problem ever comes back. The first "Hello Flex Box" rendered correctly right after.

### 4. Modularizing and hardening (July 2026)

- **Split the single file into modules** (Paint, Image, EPD, WiFi, Globals, HTTP, API, BLE), each with one job.
- **Fixed global variables defined in headers.** Every file that included the header got its own copy. I moved to `extern` declarations in the header with a single definition in a `.cpp`.
- **Hardened the HTTP path.** The proxy sometimes cold-starts slowly, and the original 8-second timeout was failing with a read timeout. I split it into a 10-second connect timeout and a 20-second read timeout, so a dead connection can be told apart from a slow server. I also create a fresh HTTPS client per request so a failed request can't leave a half-closed encrypted session behind, return early when `begin()` fails, and log library error codes by name.
- **Debugged a run of HTTP 403 errors.** The Cloud Run logs showed the proxy had handled the request normally, so the device's token wasn't the problem. The proxy was passing along a Cloudflare block (error 1003) from the upstream price service. The response body had the answer all along.
- **Gave the display its look.** Yellow background with black text after Pikachu, and the price in red. I moved up to a larger font by adding the `Font20` table that the driver's header declared but never defined, then re-spaced the rows and split boot messages onto two lines to fit 122 pixels of height.

### 5. Bluetooth on the e-paper build, platform upgrade (July – August 2026)

- **Brought Bluetooth back** on the new architecture.
- **Moved off the official PlatformIO ESP32 platform**, which is pinned to Arduino core 2.0.17, to the community pioarduino fork with Arduino core 3.3.11 and ESP-IDF 5.5.5 for its newer Bluetooth library.
- **Isolated the toolchain.** pioarduino's setup script manages whichever PlatformIO Python environment it is pointed at, and running it against the global one removed packages PlatformIO itself needed. Giving the project its own `core_dir` keeps that local.
- **Fixed three bugs in the Bluetooth-triggered redraw:**
  - `setup()` freed the frame buffer that `loop()` later drew into.
  - The panel was still hibernating when `loop()` tried to redraw, so each redraw is now wrapped in a wake and sleep.
  - The boot fetch ran twice.
- **Fixed the Bluetooth ID constants.** They were declared `constexpr` without a value, so the header never really declared them.
- **Corrected the board definition.** The build targeted `esp32-s3-devkitc-1`, which describes an 8 MB flash module with no PSRAM, with the real memory layout overridden by hand. It now targets `esp32-s3-devkitc1-n16r8`, which matches the actual hardware.
- **Added debugging and build tooling:** automatic crash-backtrace decoding, framework warning logs, a faster upload speed, and WiFiManager pinned to an exact version because of its rocky history with Arduino core 3.

## What I learned

- **Check the exact hardware revision before trusting a library.** "2.13-inch four-color Waveshare panel" describes two controllers with different startup sequences. The library's name matched; the silicon didn't.
- **Measure before you theorize.** One timing print turned "maybe it's power" into "it's stuck, not slow," which cut the search space in half.
- **The manufacturer's reference code is the specification.** Timing details like a 200 ms reset hold rarely make it into a datasheet summary.
- **Keep callbacks thin on a multitasking system.** Arduino's `setup()` and `loop()` run as one FreeRTOS task and the Bluetooth stack runs as another. The callback should record what happened, and the slow work belongs elsewhere.
- **Track who owns each piece of memory.** Freeing a buffer at the end of `setup()` looked tidy, but `loop()` still needed it.
- **C++ linkage matters as soon as there is more than one file.** That means declaring globals with `extern` in headers, defining them exactly once, and giving every `constexpr` a value.
- **Network errors come in layers.** Negative codes from the HTTP client are failures on the device. A 403 can come from any hop in the chain. Read the response body before changing your own configuration.
- **The toolchain is part of the product.** The platform pins the framework version, the framework pins the Bluetooth library, and the board definition decides how much memory the build thinks it has. All three bit me.
- **Physical limits shape the interface.** At 14 pixels per character, about 16 characters fit on a row, and 122 pixels of height leave room for four rows of text.
- **Know which pins are already spoken for.** On this module, octal PSRAM, native USB, the serial chip and the RGB LED claim pins that look free on a pinout diagram.

## Known issues and next steps

Each of these has been diagnosed and is waiting on a fix.

**Bluetooth**

1. **The service ID never makes it into the advertisement.** Building the advertisement by hand sets an internal flag that makes the library skip encoding service IDs. iOS apps find devices by scanning for a service ID, and background reconnection requires it, so an iPhone can't currently discover the device that way. The fix is to let the library build the packet itself. A 128-bit ID takes 18 of the 31 available bytes, so the manufacturer string has to move.
2. **Bluetooth only starts after Wi-Fi succeeds.** If Wi-Fi fails, `setup()` returns early, so the phone can't reach the device at exactly the moment it's needed. Starting Bluetooth first fixes it.
3. **The card fields are shared between tasks without protection.** The Bluetooth task can overwrite the card strings while `loop()` is in the middle of reading them. The plan is to copy the values once in a protected section.
4. **Advertising is restarted inside the disconnect callback**, a pattern known to be unreliable on this stack. That should move to `loop()`.
5. **The phone gets no feedback.** A "notify" characteristic could report success, HTTP errors or "Wi-Fi down" back to the app.

**Firmware**

6. **The boot fetch is duplicated** in `setup()` and `loop()` and held apart by a manual flag reset. The plan is to make `loop()` the only place that fetches.
7. **The "No card selected" message never reaches the panel**, because that branch draws the text but never refreshes the display.
8. **The test card helper is still active** in `setup()` (see the note under Building and flashing).
9. **Long card names wrap into the row below.** The OLED version had adaptive font sizing that hasn't been ported yet.
10. **HTTPS certificate checking is turned off** (`setInsecure()`). The next step is to pin the proxy's root certificate.
11. **The proxy token is compiled into the firmware and printed in the debug log.** It should come from a git-ignored config file or be provisioned at setup, and stop being logged.
12. **Power use is high.** The panel hibernates between draws, but the ESP32-S3 itself stays fully awake with Wi-Fi and Bluetooth running. Battery operation needs a sleep strategy first.
13. **Display speed is untested.** The Waveshare driver toggles the clock pin in software rather than using the chip's SPI hardware. A hardware SPI path and the driver's faster-refresh startup mode are both untried.

**Hardware**

14. **The circuit board requirements still describe the OLED.** The e-paper panel needs a sixth control pin (BUSY), and the draft pin map puts the display on GPIO 33–37, which collides with the N16R8's PSRAM on GPIO 35–37. The breadboard wiring above (GPIO 13–18) is the safe starting point.

## Glossary

| Term | Meaning |
|---|---|
| SPI | A simple clocked serial bus: the chip sends a clock signal and data on separate wires. Used here to talk to the display. |
| Bluetooth Low Energy | The low-power form of Bluetooth that phones use for accessories. |
| Service / characteristic | How a Bluetooth Low Energy device organizes its data. A service is a group, and a characteristic is one value inside it that a phone can read or write. |
| PSRAM | Extra RAM on a separate chip inside the module: 8 MB here, next to 512 KB of on-chip RAM. |
| Flash | Non-volatile storage that holds the firmware and the saved card and Wi-Fi settings. |
| FreeRTOS | The small real-time operating system underneath the ESP32 Arduino framework. It runs several tasks at once. |
| BUSY pin | An output from the e-paper controller that tells the microcontroller when it can send the next command. |
| Setup page (captive portal) | The page a phone shows automatically after joining the device's own Wi-Fi hotspot, used here to choose a home network. |
| TLS | The encryption layer behind HTTPS. |
