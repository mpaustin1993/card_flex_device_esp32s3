# ESP32-S3 Minimal PCB Board Design Requirements

## Document Purpose

This document defines draft hardware requirements for a compact PCB using the Espressif **ESP32-S3-WROOM-1-N16R8** module with the minimum practical signal set to support Wi-Fi, Bluetooth, a 7-pin SPI OLED display interface compatible with an SSD1309-style module, single-cell battery operation, USB-C device connectivity, and on/off capability.

## Target Module

- Module: **ESP32-S3-WROOM-1-N16R8**
- Supplier reference: DigiKey **5407-ESP32-S3-WROOM-1-N16R8xx-ND** family
- Relevant module capabilities: 2.4 GHz Wi-Fi 802.11 b/g/n, Bluetooth 5, integrated PCB antenna, native USB, flexible GPIOs, 3.0 V to 3.6 V supply

## Design Intent

The board shall minimize used ESP32 pins while remaining manufacturable, programmable over USB-C, battery-powered, and capable of driving an SSD1309-style SPI OLED module. The design should avoid consuming GPIOs for functions that can be handled purely in hardware, especially battery charging and power switching.

## 1. Functional Requirements

The PCB shall provide the following functions:

1. Wi-Fi and Bluetooth operation using the module's integrated radio and PCB antenna.
2. USB-C connector for 5 V input power and native USB 2.0 device connection to the ESP32-S3.
3. Single-cell lithium battery connector and charging path.
4. Regulated 3.3 V rail for the ESP32-S3 and external peripherals.
5. One SPI OLED display interface compatible with a 7-pin SSD1309-style module.
6. On/off capability using hardware power control.
7. Firmware download and debug access without requiring a separate USB-to-UART bridge.

## 2. Minimum ESP32 Pin Allocation

Wi-Fi and Bluetooth do not require dedicated external interface pins beyond correct module power delivery, grounding, and antenna layout compliance. Therefore, the minimum practical ESP32 signal allocation for this board is as follows:

### Required Nets to the ESP32-S3 Module

1. **3V3**: regulated 3.3 V input
2. **GND**: solid ground return. All module ground pins and exposed ground connections shall be tied to the main ground plane.
3. **EN**: chip enable/reset input. Required for reliable reset and hardware on/off support through the regulator enable or supervisory circuit.
4. **GPIO0**: boot strap / download mode control. Required so the board can force ROM download mode during programming or recovery.
5. **USB D-**: native USB data minus. ESP32-S3 default USB FS pin assignment is typically **GPIO19**.
6. **USB D+**: native USB data plus. ESP32-S3 default USB FS pin assignment is typically **GPIO20**.
7. **OLED SCLK**: display SPI clock signal.
8. **OLED SDA/MOSI**: display serial data input.
9. **OLED RES**: display hardware reset signal.
10. **OLED DC**: display data/command select signal.
11. **OLED CS**: display chip-select signal.

### Minimum Practical Signal Count

- Required logical nets from the ESP32 for the requested feature set: **11**
- Of these, application/control signals excluding power and ground: **9**
- If the design omits external control of **GPIO0** and relies only on automatic USB download behavior, field recovery becomes weaker and this is not recommended.

The selected SSD1309-style SPI OLED is effectively write-only in this configuration, so **MISO** is not required and is intentionally excluded from the minimum pin budget.

### Recommended Pin-Use Note

ESP32-S3 GPIO routing is flexible. Final GPIO numbers for the display interface may be selected during schematic capture and layout to simplify routing and preserve any boot-strap or USB-reserved pins. Avoid using pins with special boot-time constraints unless there is a clear routing benefit.

## 3. Suggested Minimum Interface Map

The exact GPIO mapping may be adjusted, but a practical assignment for the requested OLED module is:

- **EN**: reset and power-enable control
- **GPIO0**: boot/download control
- **GPIO19**: USB D-
- **GPIO20**: USB D+
- **GPIO36**: OLED SCLK
- **GPIO35**: OLED SDA/MOSI
- **GPIO34**: OLED DC
- **GPIO33**: OLED RES
- **GPIO37**: OLED CS

This assignment is only a draft. Final mapping shall be validated against the latest Espressif module datasheet and hardware design guidelines before layout release.

## 4. Power Architecture Requirements

The board shall support input from both USB-C 5 V and a single-cell lithium battery.

### Required Power Blocks

1. USB-C 5 V sink input.
2. Single-cell Li-ion or Li-poly battery connector.
3. Battery charging IC with power-path management preferred.
4. 3.3 V regulator sized for ESP32 transmit peaks plus OLED display load.
5. Hardware on/off element, preferably a load switch or regulator enable path.

### Electrical Requirements

1. The 3.3 V rail shall remain within the ESP32-S3 module supply limits of 3.0 V to 3.6 V under all operating conditions.
2. The 3.3 V regulator shall be sized for at least 600 mA peak capability. A design target of 1.0 A is preferred to cover RF bursts, startup current, peripheral growth, and regulator margin.
3. Input bulk capacitance and local high-frequency decoupling shall be placed near the module supply pins and regulator output.
4. Battery reverse polarity protection or keyed battery connectoring shall be provided.
5. The charging subsystem should operate without any mandatory ESP32 GPIO involvement. Charging status LEDs may be driven directly by the charger IC to avoid extra GPIO usage.

## 5. USB-C Requirements

The board shall implement USB-C as a USB 2.0 device, not as a USB host.

### Required USB-C Implementation Details

1. USB-C receptacle with **VBUS**, **GND**, **CC1**, **CC2**, **D+**, and **D-** connected.
2. **5.1 kOhm** **Rd** pulldown resistors on both **CC1** and **CC2** to advertise a sink-only device.
3. USB **D+** and **D-** routed as a short, matched differential pair to the ESP32 native USB pins.
4. ESD protection on USB data lines and connector-facing power entry is recommended.
5. **VBUS** shall feed the charger and/or power-path circuit; the ESP32 shall not be powered directly from 5 V.
6. If desired, a **VBUS** sense divider may be added, but it is not required for the minimum feature set.

### Programming Requirement

The board shall support firmware download over native USB-C. Automatic download circuitry that manipulates **EN** and **GPIO0** is preferred for ease of manufacturing and recovery. If omitted, provide at minimum a boot button on **GPIO0** and a reset button on **EN**.

## 6. Battery Requirements

1. Battery type: single-cell 3.7 V nominal lithium chemistry, 4.2 V max charge.
2. Connector: 2-pin battery connector sized for expected current and assembly method.
3. Charger: standalone linear or switching charger IC selected for thermal conditions and charge current target.
4. Protection: either protected battery pack or onboard protection strategy.
5. No dedicated ESP32 pins shall be consumed for basic charging operation. Battery measurement is optional and may be added later through an ADC divider if state-of-charge telemetry is required.

## 7. On/Off Requirements

The board shall support a true user on/off function without requiring firmware to remain active.

### Minimum Acceptable Implementations

1. Latching load switch or pushbutton power controller between battery/power-path output and the 3.3 V regulator.
2. Slide switch controlling battery input or regulator enable.
3. Regulator enable controlled by external hardware, with **EN** still available for reset.

### Recommended Implementation

Use a hardware power-path plus load-switch architecture so the battery can charge while the system is off, and so USB insertion can power the board without forcing battery discharge. This approach minimizes GPIO usage and provides the cleanest user experience.

## 8. SPI OLED Display Requirements

The board shall support a 7-pin SPI OLED display module similar to the Amazon-linked 2.42 inch SSD1309 board. That module exposes the following pins: **GND**, **VCC**, **SCL**, **SDA**, **RES**, **DC**, and **CS**.

### Required Display Connections

1. **3V3** to display **VCC**
2. **GND** to display **GND**
3. **OLED SCLK** to display **SCL**
4. **OLED SDA/MOSI** to display **SDA**
5. **OLED RES** to display **RES**
6. **OLED DC** to display **DC**
7. **OLED CS** to display **CS**

### Interface Notes

1. This OLED interface uses SPI signaling, but it is not a generic 4-wire SPI-only peripheral because it also requires **DC** and **RES**.
2. **MISO** is not required because the display module does not need to return serial data to the ESP32 in the intended operating mode.
3. The **RES** pin shall be implemented. Field reports for similar SSD1309 modules indicate reset handling is important for reliable startup.
4. The board should keep the module configured in SPI mode and should not rely on field rework of resistor options to switch between SPI and I2C.
5. The display shall be powered from **3V3** unless the exact purchased module is verified to include onboard level shifting and 5 V-safe input handling.

### Minimum Display Control Signal Budget

For this specific OLED type, the minimum practical ESP32 display signal set is:

1. **SCLK**
2. **MOSI**
3. **RES**
4. **DC**
5. **CS**

This is five ESP32 display control pins, plus the shared `3V3` and `GND` power rails.

## 9. RF and Layout Requirements

1. The PCB shall preserve the module antenna keepout area exactly as required by Espressif. No copper, traces, pours, components, or enclosure metal shall be placed in the antenna keepout zone.
2. A continuous ground reference plane shall be used under the main digital section of the module, excluding the antenna keepout region.
3. Place the module near a board edge with the antenna facing outward and away from batteries, displays, shields, and metal fasteners.
4. The 3.3 V regulator, charger, and switching nodes shall be kept away from the antenna region.
5. A 4-layer PCB is preferred for RF stability and power integrity. A 2-layer design is acceptable only if the antenna keepout, return paths, and power decoupling are handled carefully.

## 10. Reset, Boot, and Serviceability Requirements

1. Provide physical access to **EN** and **GPIO0** through buttons, test pads, or programming fixture pads.
2. Provide test access to **3V3**, **GND**, **USB D+**, **USB D-**, and the OLED interface signals.
3. Add at least one power LED or charge-status indication if current budget permits.
4. Include a manufacturing test strategy for USB enumeration, current draw, battery charging, and SPI continuity.

## 11. Minimum External Circuits Summary

The following non-ESP32 blocks are required for the requested feature set:

1. **ESP32-S3-WROOM-1-N16R8** module
2. USB-C receptacle
3. USB-C CC resistors
4. 3.3 V regulator
5. Single-cell battery connector
6. Battery charger IC, preferably with power-path management
7. Hardware on/off switch or power controller
8. Reset and boot access circuitry
9. SSD1309-style SPI OLED display connector or direct display footprint with all seven display pins accommodated
10. Decoupling capacitors, bulk capacitors, and protection components

## 12. Explicit Assumptions

1. Wi-Fi and Bluetooth use the module's integrated radio and PCB antenna; no external RF connector is required.
2. The minimum configuration includes one SSD1309-style SPI OLED display.
3. No audio, SD card, or sensor interfaces are included in the minimum pin budget.
4. Charging telemetry, battery gauging, and advanced power management are optional and intentionally excluded from the minimum design.
5. Native USB is used instead of a USB-to-UART bridge to keep the design smaller and reduce component count.
6. The reference OLED module is assumed to remain in its default SPI configuration and to expose pins **GND**, **VCC**, **SCL**, **SDA**, **RES**, **DC**, and **CS**.

## 13. Recommended Next-Step Deliverables

Before schematic release, the hardware designer should produce:

1. Final pin map cross-checked against Espressif's latest datasheet and hardware design guidelines.
2. Power tree diagram for USB, battery, charger, load switch, and 3.3 V regulator.
3. Preliminary schematic for review.
4. PCB placement sketch showing antenna keepout, OLED connector or module placement, and noisy power regions.
5. Manufacturing programming and test plan.

## 14. Bottom-Line Minimum Pin Conclusion

For the requested feature set, the minimum practical ESP32 connection set is:

**3V3**, **GND**, **EN**, **GPIO0**, **USB D-**, **USB D+**, **OLED SCLK**, **OLED SDA/MOSI**, **OLED RES**, **OLED DC**, and **OLED CS**.

That is the smallest sensible pin set that still preserves USB-C programming, SSD1309-style SPI OLED support using all required display pins, hardware recoverability, battery-powered operation through external power hardware, and true on/off capability.

## Draft Status

This document is a design requirements draft, not a released schematic. Final implementation shall be verified against the latest Espressif **ESP32-S3-WROOM-1** datasheet, reference schematics, USB-C compliance guidance, battery charger datasheets, and the chosen fabrication stackup.