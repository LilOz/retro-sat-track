# ORBIT six-AA enclosure

This revision mounts six alkaline AAs in a flat series holder under the ESP32 tray. The cells lie about 15 mm above the base. A removable hatch carries the holder, and the rear cover carries the MP1482 Mini-360 buck converter.

- [Editable Fusion assembly](ORBIT-six-AA.f3d)
- [STEP assembly](ORBIT-six-AA-assembly.step)

| Part | STL | STEP |
| --- | --- | --- |
| Shell | [Print](02-six-AA-shell.stl) | [Model](02-six-AA-shell.step) |
| Rear cover with Mini-360 pad | [Print](03-Mini-360-rear-cover.stl) | [Model](03-Mini-360-rear-cover.step) |
| ESP32 tray with revised lower screw positions | [Print](06-ESP32-tray-six-AA.stl) | [Model](06-ESP32-tray-six-AA.step) |
| Bottom hatch and battery cradle | [Print](07-six-AA-bottom-hatch.stl) | [Model](07-six-AA-bottom-hatch.step) |

Reuse the [front panel](../01-Ivory-front-panel.stl), [bezel](../04-Charcoal-landscape-bezel.stl) and [display carrier](../05-Replaceable-MSP3525-display-carrier.stl). The four STL files above replace the matching USB enclosure parts or add the battery hatch. Use the revised tray with the six-AA shell so the lower screws line up.

## Fit checks

1. **Bottom hatch first.** Test the empty holder and strap before loading the batteries. The model uses an [open COMF BH-361A](https://www.comf-hk.com/wp-content/uploads/BH-361A-Data-Sheet.pdf) with flying leads, nominally [111 × 48 × 17 mm](https://challengeelectronics.com/downloads/catalogs/pdf/ShortForm_Vol5_RevA.pdf#page=8). Feed a thin reusable strap up to 10 mm wide through the bridge and wrap it along the length of the holder. Check that the lead exit clears the cradle and the four M3 × 8 mm countersunk screws sit flush.
2. **Display carrier and bezel.** Dry-fit the non-touch MSP3525 before soldering. The PCB is 98 × 55.5 mm, and the bezel window is 74.2 × 49.8 mm. Turn on the screen to centre the active image before tightening the carrier. Use a small section of the front-panel model to test encoder and toggle bushings, nut engagement and knob click travel before printing the full front.
3. **ESP32 tray and rear cover.** Strap the actual DevKit to the tray and plug in the intended USB-C cable. Check connector position, the cable bend and the buck board's fit on the rear pad. Leave the trimmer accessible with the rear cover removed. Apply thin insulating mounting tape beneath the buck converter.
4. **Shell last.** Test the lower hatch and rear-cover hardware before gluing anything. The nominal holder has 0.9 mm clearance to the tray. Install the M3 inserts and drop the loaded hatch by hand to check the real withdrawal path and lead slack before closing the enclosure.

## Wiring and service

Run battery positive through the POWER toggle to the buck input. Run battery negative directly to input ground. With the ESP32 and screen unplugged, adjust the buck to 5.0 V. Run a removable, keyed two-pin connector from its output to the shared 5 V and ground for the DevKit and display. Unplug this connector before applying USB power. Leave slack in the battery leads for the hatch and give the rear-cover assembly enough slack to open for service.

Solder the display wires at the labelled header pads. Route the short SPI bundle beside the carrier and away from the hatch opening. Keep a ground wire beside the SPI clock and anchor the bundle near the display so it cannot pull on the solder joints. Keep loose leads clear of tray screws, the ESP32 antenna and the hatch seam.

With the reported draw below 200 mA, expect roughly 10–13 hours from six fresh alkaline cells at room temperature if the reading was taken at the regulated 5 V output and is close to 200 mA during normal use. Battery brand, backlight, Wi-Fi activity and regulator losses affect runtime. [Energizer constant-power curves](https://media.distrelec.com/Web/Downloads/_t/ds/MAX-EU-AA_eng_tds.pdf#page=2)

Fusion's interference check cleared the loaded hatch's removal path. Each updated STL was checked for a single connected mesh with closed edges. The assembled hardware fit, electrical performance and battery runtime still need a bench test.
