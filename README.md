# ColaControl Station

One small box that watches a grow tent and runs the fan and humidifier. It works on your own network, with no cloud account.

A [Cola Forests](https://colaforests.com/pages/colacontrol) build. See the 3D tent, the parts list and prices on that page.

> **Status: design stage.** The firmware compiles on ESPHome 2026.10.2. It has not been run on real hardware, and the 3D parts have not been printed yet. We are building it on video.

## What it does

- Reads air temperature, humidity, CO2, light, leaf temperature, two soil probes and water temperature
- Works out leaf VPD (how hard the air pulls water from the leaves)
- Shows it all on a 2.8 inch screen and a local web page
- Turns on the exhaust fan when the tent is too hot or too humid
- Turns on the humidifier when it is too dry, but never while venting or when the floor is wet
- If the canopy sensor stops answering, it runs the fan and stops the humidifier

Auto mode is always off after a power cut, until you turn it back on.

## Wiring

| Part | ESP32 pins |
|---|---|
| SCD41, SHT31, BH1750, MLX90614 (optional) | SDA 21, SCL 22 |
| ILI9341 screen, in SPI mode | CLK 18, MOSI 23, CS 25, DC 26, RST 27 |
| Soil probes A and B | 32 and 33 |
| DS18B20 water probe | 13, with a 4.7k resistor to 3V3 |
| Leak sensor | 14 |
| Auto button | 19 to GND |

## Install

1. Install [ESPHome](https://esphome.io).
2. Copy `secrets.example.yaml` to `secrets.yaml` and fill it in.
3. In `colacontrol.yaml`, replace the two plug addresses with your own.
4. Plug in the ESP32 and run `esphome run colacontrol.yaml`.
5. Calibrate the soil probes: note the reading in dry air, then in water, and put both in the file.

## 3D parts

`3d-print/` holds the box, lid, pole clip (print two) and sensor shade. Screen window and pole size are estimates: measure yours, change the numbers at the top of `change_sizes.py`, and run it with an output folder name. It needs Python with `numpy`, `trimesh` and `manifold3d`.

## Safety

Low voltage only. Never wire wall power to this board. Use ready-made smart plugs, a GFCI outlet, and keep plugs off the floor. Do not run heaters or grow lights through the plugs. Watch it closely before you trust it.

For adults 21 and over. Follow your local growing laws.

## License

MIT. Use it, change it, share it, and keep the credit. See `LICENSE`.
