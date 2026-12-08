# ORBIT six-AA enclosure

A removable bottom hatch carries six alkaline AAs under the ESP32 tray. The rear cover carries the MP1482 Mini-360 buck converter.

- [Editable Fusion assembly for the stacked holder](stacked-holder/ORBIT-stacked-six-AA.f3d)
- [STEP assembly for the stacked holder](stacked-holder/ORBIT-stacked-six-AA-assembly.step)
- [Editable Fusion assembly for the flat holder](ORBIT-six-AA.f3d)
- [STEP assembly for the flat holder](ORBIT-six-AA-assembly.step)

| Part | STL | STEP |
| --- | --- | --- |
| Shell | [Print](02-six-AA-shell.stl) | [Model](02-six-AA-shell.step) |
| Rear cover with Mini-360 pad | [Print](03-Mini-360-rear-cover.stl) | [Model](03-Mini-360-rear-cover.step) |
| ESP32 tray with revised lower screw positions | [Print](06-ESP32-tray-six-AA.stl) | [Model](06-ESP32-tray-six-AA.step) |
| Bottom hatch for the stacked Aboiledy holder | [Print](stacked-holder/07-stacked-six-AA-bottom-hatch.stl) | [Model](stacked-holder/07-stacked-six-AA-bottom-hatch.step) |
| Bottom hatch for the flat COMF holder | [Print](07-six-AA-bottom-hatch.stl) | [Model](07-six-AA-bottom-hatch.step) |

Reuse the [front panel](../01-Ivory-front-panel.stl), [bezel](../04-Charcoal-landscape-bezel.stl) and [display carrier](../05-Replaceable-MSP3525-display-carrier.stl). Choose the hatch for your holder. Use the revised tray with the six-AA shell so the lower screws line up.

## Fit checks

1. **Bottom hatch first.** The stacked Aboiledy cradle has a 60 × 48.6 mm pocket. The listing gives about 56 × 45 × 30 mm in its product description and shows PP3-style snap terminals. Another height appears in the listing, so check the delivered holder and fitted snap lead before printing. Feed a thin 10 mm strap through the bridge and keep the snap lead clear of the hatch seam. The flat hatch fits the COMF BH-361A. Check that all four M3 × 8 mm countersunk screws sit flush. [Aboiledy listing](https://www.amazon.co.uk/dp/B0FXX3HHPL)
2. **Display carrier and bezel.** Dry-fit the non-touch MSP3525 before soldering. The PCB is 98 × 55.5 mm, and the bezel window is 74.2 × 49.8 mm. Turn on the screen to centre the active image before tightening the carrier. Use a small section of the front-panel model to test encoder and toggle bushings, nut engagement and knob click travel before printing the full front.
3. **ESP32 tray and rear cover.** Strap the actual DevKit to the tray and plug in the intended USB-C cable. Check connector position, the cable bend and the buck board's fit on the rear pad. Leave the trimmer accessible with the rear cover removed. Apply thin insulating mounting tape beneath the buck converter.
4. **Shell last.** Test the lower hatch and rear-cover hardware before gluing anything. The modeled stacked holder has 2.1 mm clearance to the tray. The flat holder has 0.9 mm of nominal clearance. Install the M3 inserts and drop the loaded hatch by hand to check the real withdrawal path and lead slack before closing the enclosure.

## Wiring and service

Run battery positive through the POWER toggle to the buck input. Run battery negative directly to input ground. With the ESP32 and screen unplugged, adjust the buck to 5.0 V. Run a removable, keyed two-pin connector from its output to the shared 5 V and ground. Branch that supply to the screen VCC and to the DevKit. If the DevKit lacks a verified 5 V input pad, power it through its USB connector. Unplug this connector before applying USB power. Leave slack in the battery leads for the hatch and give the rear-cover assembly enough slack to open for service.

Solder the display wires at the labelled header pads. Route the short SPI bundle beside the carrier and away from the hatch opening. Keep a ground wire beside the SPI clock and anchor the bundle near the display so it cannot pull on the solder joints. Keep loose leads clear of tray screws, the ESP32 antenna and the hatch seam.

With the reported draw below 200 mA, expect roughly 10–13 hours from six fresh alkaline cells at room temperature if the reading was taken at the regulated 5 V output and is close to 200 mA during normal use. Battery brand, backlight, Wi-Fi activity and regulator losses affect runtime. [Energizer constant-power curves](https://media.distrelec.com/Web/Downloads/_t/ds/MAX-EU-AA_eng_tds.pdf#page=2)

Fusion's interference check cleared the loaded hatch's removal path. The stacked and flat hatch profiles were both checked. Each updated STL was checked for a single connected mesh with closed edges. The assembled hardware fit, electrical performance and battery runtime still need a bench test.
