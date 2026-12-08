# ORBIT Compact

The enclosure body is **120 × 145 × 76 mm**. The non-touch MSP3525 display has a 73.44 × 48.96 mm active image. It spans 61% of the front width and 34% of its height.

- [Editable Fusion assembly](ORBIT-Compact.f3d)
- [All seven STL print parts](ORBIT-Compact-print-parts.zip)

![ORBIT Compact in Fusion](ORBIT-Compact.png)

Use the seven parts from this set together. The compact hatch is sized for the stacked Aboiledy six-AA holder and leaves room for its PP3 snap lead. The holder drops out through the floor, the ESP32 tray sits above it, and the Mini-360 mounts on the rear cover.

Print the hatch first and check the holder and snap lead. Then dry-fit the display carrier, bezel, controls and USB cable before committing to the full shell. The modeled loaded hatch cleared the surrounding components along its removal path. All seven STLs passed the closed and connected mesh check. Physical fit still needs a dry run with the delivered parts.

## Display fit

The carrier forms the inside border around the screen. The revised front panel and carrier bring the glass 4.3 mm closer to the front. The carrier lip sits 0.6 mm from the glass in Fusion.

For an existing Compact build, reprint [01-front-panel.stl](01-front-panel.stl) and [05-display-carrier.stl](05-display-carrier.stl) as a pair. Use matte black filament for the carrier. Print both parts with their flat front faces down.

Fit the heat-set inserts, screw the carrier to the back of the panel, then seat the LCD PCB on the four pads and fit its screws and washers. Dry-fit the bezel and check that the carrier clears the glass and that the full image is visible before closing the case.

## Fasteners and mounting

These quantities are for one ORBIT Compact enclosure.

| Where | What to use |
| --- | --- |
| **Front panel and rear cover to shell** | **8 × M3 × 16 mm pan-head screws** and **8 × standard M3 hex nuts**. Four per panel. |
| **Display carrier to front panel** | **4 × M3 × 6 mm low-profile button-head screws** into **4 × M3 heat-set inserts**. Fit these screws before installing the LCD PCB. |
| **LCD PCB to display carrier** | **4 × M2.5 × 5 mm pan-head screws**, **4 × thin M2.5 nylon washers** under the heads, and **4 × M2.5 heat-set inserts** in the carrier. Tighten just enough to hold the PCB flat. |
| **ESP32 tray to shell** | **4 × M3 × 6 mm pan-head screws** into **4 × M3 heat-set inserts**. |
| **Battery hatch to shell** | **4 × M3 × 8 mm, 90° countersunk screws** into **4 × M3 heat-set inserts**. Buy **DIN 7991 with a 6 mm head**. The printed recess is 6.4 mm across, so check the head diameter if the listing uses another standard. [Countersunk screw dimensions](https://www.ugatu.com/media/uploads/pdf/fichas-tecnicas/ISO_10642_DIN_7991.pdf) |

**Insert totals:** **12 × M3**, nominal **4.6 mm outside diameter × 5 mm long**, and **4 × M2.5**, nominal **3.5 mm outside diameter × 4 mm long**. Install them before fitting the electronics. Try one of each in a scrap print first because insert dimensions and printed holes vary.

- **Encoders and toggles:** Use their own threaded nuts and washers. Use the knobs’ grub screws on the encoder shafts.
- **Bezel:** Use the printed locating pegs and a couple of thin strips of double-sided tape outside the screen opening.
- **ESP32 and USB cable:** Use two small cable ties over insulating foam pads to hold the DevKit, plus one tie at the rear opening for cable strain relief.
- **Mini-360 and battery holder:** Use thin insulating double-sided foam tape under the buck board and a thin **10 mm strap** through the hatch bridge for the AA holder.
