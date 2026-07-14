# Direct Arduino Ethernet Tank Check

This version removes the ESP32. The 10 graphite probe ends connect directly to the Arduino Uno setup: 1 base/common rod goes to `GND`, and 9 sensing rods go to safe Arduino input pins. The Arduino Ethernet shield serves the same dashboard/API from the SD card.

## Files

- `Direct_Arduino_Ethernet_TankCheck.ino` - upload this sketch to the Arduino Uno.
- `SD_CARD/INDEX.HTM` - copy this file to the Ethernet shield SD card root.
- `wiring-diagram.svg` - wiring picture for the direct Arduino setup.

## Network

- Arduino IP: `192.168.10.222`
- Dashboard URL: `http://192.168.10.222/`
- API URL: `http://192.168.10.222/tank-level`

## Probe Logic

- `0` = Wet / water detected
- `1` = Dry / no water
- Each sensing pin uses `INPUT_PULLUP`, so every sensing rod is pulled to `GND` through the water and the base/common graphite rod when wet.

## Pin Mapping

The base/common graphite rod connects to Arduino `GND`. The 9 sensing rods are ordered from the bottom of the tank to the top.

| Connection | Arduino Pin | Position |
|---:|---|---|
| Base/Common | GND | Lowest/common graphite rod |
| Level 1 | D2 | Lowest sensing rod |
| Level 2 | D3 | Above level 1 |
| Level 3 | D5 | Above level 2 |
| Level 4 | D6 | Above level 3 |
| Level 5 | D7 | Above level 4 |
| Level 6 | D8 | Above level 5 |
| Level 7 | D9 | Above level 6 |
| Level 8 | A0 | Above level 7 |
| Level 9 | A1 | Top / highest sensing rod |

## Reserved Pins

Do not use these pins for tank probes on an Uno with Ethernet shield:

- D4: SD card chip select
- D10: Ethernet chip select
- D11, D12, D13: SPI bus for Ethernet/SD
- D0, D1: Serial upload/debugging

## Important Hardware Note

This 1 base + 9 sensing rod layout is safe for an Arduino Uno with Ethernet shield because it avoids the reset/serial pins and the Ethernet/SD pins. If you later need more than 9 sensing levels, use one of these options:

- Arduino Mega with Ethernet shield
- I/O expander such as MCP23017
- Multiplexer/shift-register input board

## Long Ethernet Cable

Use a normal Ethernet cable from the Ethernet shield RJ45 port to your router/switch. The long cable is for network communication only. It does not change the probe wiring.

Keep the tank probe wires as short and clean as practical. If the probe wires are long, readings can become noisy; add a stable common ground/reference probe in the tank and consider small debounce/filtering if the display flickers.
