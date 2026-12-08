# Assembly and wiring

[Shopping list](BOM.md) · [CAD downloads](cad/enclosure/) · [screen concept](UI-CONCEPT.md) · [firmware status](../README.md)

## Layout and fit

Body **120 × 145 × 76 mm**. The stacked six-AA holder drops out through the bottom hatch. The Mini-360 mounts on the removable rear cover and the ESP32 tray sits above the batteries.

| Part | CAD reference in mm | Before printing |
| --- | --- | --- |
| MSP3525 no-touch PCB | 98 × 55.5, 1.6 mm thick, 92 × 49.5 hole pitch | Confirm the PCB outline and use the factory header with the pins facing into the enclosure |
| Active area and front opening | 73.44 × 48.96 image and 74.2 × 49.8 opening | Centre the image with the display powered |
| Display carrier | 107 × 65.5, 2 mm plate with 3 mm LCD mounting bosses | Dry-fit the glass, PCB and leads before tightening |
| ESP32 tray | 106 × 64 with four M3 fixings | Check the actual DevKit and keep the antenna opening clear |
| Rear USB entry | 16 × 10 opening and two tie slots | Check the moulded plug and cable bend |
| Aboiledy stacked six-AA holder | Nominal 56 × 45 × 30, cradle pocket 60 × 48.6 | The listing gives conflicting dimensions. Measure the holder and dry-fit it with the PP3 snap lead. [Holder listing](https://www.amazon.co.uk/dp/B0FXX3HHPL) |

The CAD uses nominal component envelopes. The loaded hatch and surrounding parts cleared in Fusion. Check the physical fit and the cable slack on the assembled unit.

## Power and pin map

The buck converter supplies a shared 5 V rail for the ESP32 DevKit and display. Display logic uses 3.3 V.

| Signal | ESP32 GPIO / connection |
| --- | --- |
| SCK / SDI(MOSI) / SDO(MISO) | 12 / 11 / unused by the firmware (write-only SPI) |
| LCD_CS / LCD_RS (D-C) / LCD_RST | 10 /9 /14 |
| LED backlight control | Reserve 15; verify control polarity/current against the actual schematic before connecting; leave default-on for first light |
| VIEW encoder A / B / push | 4 / 5 / 6 |
| SELECT encoder A / B / push | 16 / 17 / 18 |
| ZOOM toggle | GPIO 7 to GND when closed |
| POWER toggle | Battery positive upstream of the buck converter. See below. |
| SD_CS | 10 kΩ to ESP32 3V3; card slot unused |
| Touch pins, battery GPIO2 | Unconnected |

Both encoder commons, both push-switch returns, and the ZOOM return connect to GND. The firmware enables pull-ups on those signal inputs. An open toggle selects the close globe view. Closing it selects the wide view, which scales Earth and the orbital path together. A short press on VIEW changes the globe's camera mode.

Avoid boot straps 0/3/45/46, USB 19/20 and flash/PSRAM 26–37. Check the **44-pin** candidate's pin labels, USB connector choice and module memory variant. Use short SPI leads, ideally ≤10 cm, with adjacent grounds.

### Power toggle

Use six alkaline AA cells in series with the stacked holder and a PP3 snap lead. Wire battery positive through the POWER toggle to `IN+` on the Mini-360 and battery negative to `IN−`. For a three-lug ON–ON toggle, use the common and the throw that closes in the desired ON position. Insulate the unused terminal.

With the ESP32 and screen disconnected, check polarity at the battery lead and set the buck output to **5.0 V**. Split the regulated 5 V output and common ground to the screen and DevKit. If the DevKit lacks a verified **5 V input** pad, feed it through its USB-C socket using a suitable 5 V power lead while the screen takes its own branch from the regulated supply.

Use a removable output connection so you can disconnect the buck before plugging in USB for programming. Leave service slack for the hatch and rear cover. Solder display wires to the factory header, insulate each joint, and anchor the bundle so it cannot pull on the pins. [ESP32-S3 DevKit power options](https://docs.espressif.com/projects/esp-dev-kits/en/latest/esp32s3/esp32-s3-devkitc-1/user_guide_v1.0.html#power-supply-options)

## Build

1. **Print the battery hatch first.** Dry-fit the empty holder with its PP3 lead and strap. Check the countersunk screws sit flush.
2. **Dry-fit the display carrier, bezel, controls and ESP32 tray.** Check the screen alignment, connector clearance and USB cable bend before printing the full shell.
3. **Install the heat-set inserts before the electronics.** Follow the [Compact fastener guide](cad/enclosure/compact/README.md#fasteners-and-mounting) for sizes and quantities. Fit the display and controls, then secure the ESP32 and regulator.
4. **Bench-test the 5 V rail and controls.** Verify operation with the backlight on and Wi-Fi active. Test the loaded hatch’s removal path and cable slack before closing the enclosure.

[MSP3525 manufacturer](https://www.ronboe.com/shop/msp3525/) · [family mechanical drawing](https://manuals.plus/m/b19a9ff6dabe51bb10851c12a399a0ba7ec1a1a8baeee17ada31d1aa02a08ef6.pdf)
