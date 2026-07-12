# Direct Arduino Ethernet Tank Check

This version removes the ESP32. The tank probes connect directly to the Arduino Uno, and the Arduino Ethernet shield serves the same dashboard/API from the SD card.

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
- Each probe pin uses `INPUT_PULLUP`, so every probe wire should be pulled to `GND` through the water/common reference when wet.

## Pin Mapping

Probe order is from the bottom of the tank to the top.

| Tank Level | Arduino Pin | Position |
|---:|---|---|
| 1 | D2 | Bottom / lowest probe |
| 2 | D3 | Above level 1 |
| 3 | D5 | Above level 2 |
| 4 | D6 | Above level 3 |
| 5 | D7 | Above level 4 |
| 6 | D8 | Above level 5 |
| 7 | D9 | Above level 6 |
| 8 | A0 | Above level 7 |
| 9 | A1 | Above level 8 |
| 10 | A2 | Above level 9 |
| 11 | A3 | Above level 10 |
| 12 | A4 | Above level 11 |
| 13 | A5 | Top / highest probe |

## Reserved Pins

Do not use these pins for tank probes on an Uno with Ethernet shield:

- D4: SD card chip select
- D10: Ethernet chip select
- D11, D12, D13: SPI bus for Ethernet/SD
- D0, D1: Serial upload/debugging

## Important Hardware Note

An Arduino Uno with Ethernet shield has enough safe pins for 13 direct probes. If you need the old 19 or 20 probe count, use one of these options:

- Arduino Mega with Ethernet shield
- I/O expander such as MCP23017
- Multiplexer/shift-register input board

## Long Ethernet Cable

Use a normal Ethernet cable from the Ethernet shield RJ45 port to your router/switch. The long cable is for network communication only. It does not change the probe wiring.

Keep the tank probe wires as short and clean as practical. If the probe wires are long, readings can become noisy; add a stable common ground/reference probe in the tank and consider small debounce/filtering if the display flickers.
