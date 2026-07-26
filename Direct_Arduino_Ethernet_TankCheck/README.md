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
- The firmware now samples each probe multiple times, remembers wet readings, and fills all lower levels when a higher level is wet. This prevents the dashboard from flickering dry every time one probe misses a weak wet signal.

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

Use a proper Cat5e or better Ethernet cable from the shield RJ45 port to your router/switch. A 30-40 metre cable is within normal Ethernet distance, but all plugs, twisted pairs, and conductors must be correctly terminated. The long cable is for network communication only. It does not change the probe wiring.

Keep the tank probe wires as short and clean as practical. If the probe wires are long, readings can become noisy; add a stable common ground/reference probe in the tank and consider small debounce/filtering if the display flickers.

## Automatic Ethernet Recovery

The sketch keeps the same static IP and web/API flow, but Ethernet startup is now more defensive:

1. It waits 3 seconds after power-on so the Uno, shield, and supply can stabilize.
2. It deselects the SD card before starting or checking Ethernet.
3. It preserves the original known-working order: SD initialization first, then Ethernet.
4. A failed SD card no longer freezes the Arduino; `/tank-level` can still start and SD initialization is retried.
5. It retries if the Ethernet controller itself is not detected.
6. W5200/W5500 shields are restarted once when a disconnected link returns.
7. A W5100 cannot report cable state, so it receives one delayed startup retry instead of being reset repeatedly. Its PHY handles normal cable reconnection internally.

Use the current official Arduino `Ethernet` library (2.0.2 or newer), because the recovery code uses `Ethernet.hardwareStatus()` and `Ethernet.linkStatus()`.

### What The Shield LEDs Mean

- `PWR`: should stay on.
- `LINK`: should stay on when the cable and router/switch port have negotiated a link.
- `100M`: on only when the negotiated speed is 100 Mbps.
- `FULLD`: on only for full-duplex mode.
- `RX` / `TX`: blink only when packets are received/sent.
- `COLL`: should normally remain off; it indicates collisions, not a successful connection.

Code can reinitialize the Ethernet controller, IP address, and server sockets. It cannot repair a cable with a broken pair, a loose RJ45 plug, a weak power supply, or a failed Ethernet PHY. If only `PWR` is on after the automatic retries, test the exact 30-40 m cable with a cable tester and test the Arduino beside the router with a short known-good cable.

For reliable power, use a stable supply with enough current for both the Uno and Ethernet shield. Arduino recommends accounting for the current needed by the board and every attached shield; a good 5 V USB supply rated for at least 1 A is a practical test supply. Do not feed 5 V into the barrel jack.

## Stability Fixes If Wet Shows Dry

Your videos show the Arduino/web dashboard staying connected while the sensor values read dry most of the time. That means the problem is very likely in the probe electrical path, not the web page.

Apply these fixes before uploading/testing again:

1. Confirm the base/common graphite rod wire is connected to Arduino `GND`, not `5V`, `3.3V`, `VIN`, or shield ground only.
2. Confirm there is no connection to `D0`, `D1`, `D4`, `D10`, `D11`, `D12`, or `D13`.
3. Scrape/sand the graphite contact points and make the wire-to-graphite joints tight. Loose graphite joints can work for a few minutes and then fail.
4. Keep sensing wires away from the Ethernet cable and power wires where possible.
5. If the tank water is clean/low-conductivity, the Uno internal pull-up can be too strong. For the most reliable hardware fix, add one `470k` to `1M` resistor from each sensing pin to `5V`, then set `USE_INTERNAL_PULLUPS` to `0` in the sketch before uploading. Do not add these resistors while leaving `USE_INTERNAL_PULLUPS` as `1`; the internal pull-up will still dominate.
6. If readings become worse after minutes, that is usually electrode polarization from DC sensing. The current firmware masks short dropouts, but the real hardware cure is weaker pull-ups, clean graphite, and secure common/base grounding.
