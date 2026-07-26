# One-Time Fix Checklist

Use this checklist before the next upload/test so you do not have to redeploy repeatedly.

## What The Videos Show

- `first 20 minutes.mp4`: the Arduino dashboard stays live, but the wet levels jump between about 1/9, 2/9, 3/9, and 4/9. That means the webserver is working but the probe readings are noisy/intermittent.
- `now 1.mp4`: the dashboard still says live, but almost every reading is 0/9 dry. A wet reading appears only briefly around level 5 / D7.
- `now 2.mp4`: same mostly dry behavior, with occasional loss of live signal near the end.

The main problem is therefore not the dashboard. It is the electrical reading from the graphite/water probes.

## Firmware Fix Already Applied

The sketch now:

- Reads each probe 30 times per API request.
- Treats any short LOW pulse as wet.
- Keeps a wet level latched until about 60 dry API reads confirm it is really dry.
- Makes the tank display physically consistent: if level 5 is wet, levels 1-4 are also reported wet.

This is designed for your exact symptom: 4-5 rods are actually wet, but only one wet pulse appears occasionally.

## Files To Use

- Upload `Direct_Arduino_Ethernet_TankCheck.ino`.
- Copy only `SD_CARD/INDEX.HTM` to the SD card root.
- Do not use `INDEX.HTMLOLD`; it contains the old 20-pin ESP dashboard map.

## Ethernet Power-On And Reconnection

- The updated sketch waits 3 seconds at boot and preserves the original working order: SD first, then Ethernet.
- W5200/W5500 shields are restarted once when a disconnected link returns.
- W5100 shields cannot report link state. The sketch makes one delayed startup retry, then leaves the controller stable instead of resetting it every 15 seconds.
- A failed SD card no longer freezes the Arduino; `/tank-level` can still start and SD initialization is retried.
- Keep IP `192.168.10.222` reserved for this Arduino and make sure no other device uses it.

Expected LEDs:

- `PWR` stays on.
- `LINK` stays on after a cable connection is negotiated.
- `RX` and `TX` blink only during traffic.
- `100M` and `FULLD` depend on the router/switch negotiation.
- `COLL` should normally stay off.

If only `PWR` is on, first test with a short known-good cable next to the router. If the short cable works but the 30-40 m cable does not, repair/re-terminate or replace the long cable; software cannot create a physical Ethernet link through a bad pair. Also test with a stable 5 V USB supply rated for at least 1 A.

## Exact Wiring

| Probe End | Arduino Pin |
|---|---|
| Base/common graphite rod | GND |
| Level 1, lowest sensing rod | D2 |
| Level 2 | D3 |
| Level 3 | D5 |
| Level 4 | D6 |
| Level 5 | D7 |
| Level 6 | D8 |
| Level 7 | D9 |
| Level 8 | A0 |
| Level 9, highest sensing rod | A1 |

Do not connect probes to `D0`, `D1`, `D4`, `D10`, `D11`, `D12`, or `D13`.

## Hardware Fixes With Highest Impact

1. Make the base/common graphite rod connection very solid and connect it directly to Arduino `GND`.
2. Clean or lightly sand every graphite end. Graphite contact can become unreliable after sitting in water.
3. Keep the sensing wires separated from the Ethernet cable and power wires.
4. Check the Arduino power supply. Use a stable external supply if USB/router power is weak.
5. If it still reads dry while rods are wet, the water resistance is too high for `INPUT_PULLUP`. The stronger hardware fix is:
   - Add one `470k` to `1M` resistor from each sensing pin to Arduino `5V`.
   - Change `USE_INTERNAL_PULLUPS` from `1` to `0` in the sketch before uploading.
   - Keep the base/common graphite rod on `GND`.

## Expected Result After This Firmware

If any wet rod from level 1-9 is detected even briefly, the dashboard should hold that water level instead of dropping back to dry every second.
