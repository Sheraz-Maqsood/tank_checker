# Arduino Probe Input Test

This diagnostic sketch tests the Arduino Uno input pins without Ethernet, SD,
the dashboard, wet latching, or sensor filtering.

## Test Procedure

1. Disconnect all graphite probe wires.
2. The Ethernet shield may remain stacked for the first test.
3. Upload `Direct_Arduino_Probe_Input_Test.ino`.
4. Open Serial Monitor at `9600` baud.
5. With no jumper connected, every pin should show `1`.
6. Connect a short jumper from an Arduino power-header `GND` pin to one input
   at a time: `D2`, `D3`, `D5`, `D6`, `D7`, `D8`, `D9`, `A0`, and `A1`.
7. The pin being grounded must immediately show `0`; all other pins should
   remain `1`.

Example with only D2 connected to GND:

```text
D2=0  D3=1  D5=1  D6=1  D7=1  D8=1  D9=1  A0=1  A1=1  | grounded=1
```

## Reading The Result

- Pin changes to `0`: the Uno input, jumper, GND, and that header contact work.
- None of the pins changes: use a different jumper and the second GND pin.
- Works with the Ethernet shield removed but not through its upper headers:
  the shield header/socket is defective or making poor contact.
- Still does not work on a bare Uno: verify the pin voltage with a multimeter;
  if it reaches 0 V but reads `1`, the Uno/ATmega input is likely damaged.

After testing, upload the production sketch again:

`Direct_Arduino_Ethernet_TankCheck/Direct_Arduino_Ethernet_TankCheck.ino`
