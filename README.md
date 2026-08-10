# Dependable automatic-fill controller (Arduino Uno R4 WiFi)

This repository contains a deliberately small first version of an automatic-fill
controller. It uses **one upper-level sensor**, opens a normally closed 24 V AC
sprinkler valve when the level is low, and closes the valve when the sensor reports
full. A maximum run timer latches the system off if the tank never fills.

> **Important:** Water and electricity are a hazardous combination. Keep the Arduino,
> transformer, relay, splices, and receptacles in dry, listed enclosures with strain
> relief. Use a GFCI-protected receptacle and a properly fused/listed transformer.
> Do not work on wiring while the transformer is plugged in. If any line-voltage
> wiring is exposed or modified, use a qualified electrician.

## Before connecting the listed parts

The named parts are not all directly compatible:

* The CENTROPOWER transformer produces **24 V AC** for the Rain Bird valve.
* A relay board advertised as “DC 24V” normally needs **24 V DC**, not 24 V AC.
  Do not power either AEDIKO or HiLetgo board from this transformer unless its own
  data sheet explicitly says its coil/input supply accepts 24 V AC.
* The Uno R4 uses 5 V GPIO. Never put 24 V, whether AC or DC, on an Arduino pin.
* CQRobot sells several sensors under similar names. Find the exact SKU and its wire
  table. Its signal must be a dry contact, open collector, or a logic output limited
  to 0–5 V before it can connect to `D2`. If the signal can reach its supply voltage,
  use a correctly designed optocoupler/interface rather than connecting it directly.
* The Waveshare display is a Raspberry Pi HAT, not a beginner-friendly Arduino shield.
  It is intentionally omitted from this safety-first version. Status is shown in the
  Arduino IDE Serial Monitor instead.

The simplest next purchase is a reputable **5 V Arduino-compatible relay module**
whose contacts are rated for at least 24 V AC and the valve's measured inrush current.
The module must accept 5 V logic and default OFF when its input is disconnected. Do
not use a breadboard for the valve-current path.

## Wiring

### Low-voltage control side (Arduino unplugged)

| Arduino | Connect to | Notes |
|---|---|---|
| `5V` | compatible sensor/module VCC | Only after checking each exact data sheet |
| `GND` | sensor/module logic GND | Common only on the low-voltage logic side |
| `D2` | safely conditioned sensor signal | Must remain between 0 V and 5 V |
| `D4` | one side of momentary reset button | Other side goes to GND; optional |
| `D7` | relay module input | The sketch drives this output OFF before setup completes |

Do **not** connect a bare relay coil to an Arduino pin. Use a relay module with a
driver transistor and flyback protection. Initially leave the valve transformer
unplugged and test using only the module's indicator/relay click.

### Isolated 24 V AC valve loop

After the control-side test succeeds:

```text
transformer lead A ─────────────── valve wire A
transformer lead B ── relay COM
relay NO ───────────────────────── valve wire B
relay NC ── not connected
```

Use `NO` (normally open), not `NC`, so loss of Arduino power closes the normally
closed valve. The transformer secondary and valve wires have no polarity. Keep this
loop isolated from Arduino `5V`, `GND`, and GPIO. The hose vacuum breaker is plumbing
protection, not an electrical component; local plumbing rules may require a different
backflow device or an air gap.

## Configure and upload

1. Install Arduino IDE 2.x and the **Arduino UNO R4 Boards** package.
2. Open `arduino/AutoFillController/AutoFillController.ino`.
3. In the configuration block, set `SENSOR_ACTIVE_HIGH` from the exact sensor data
   sheet and set `RELAY_ACTIVE_HIGH` for the relay module. Many relay modules are
   active-low.
4. Set `MAX_FILL_TIME_MS` to a conservative measured limit. Start with the included
   10-minute value; do not make it unlimited.
5. Select **Arduino UNO R4 WiFi**, select its port, then click **Upload**.
6. Open Serial Monitor at **115200 baud**.

## Dry test (no water and transformer unplugged)

1. Power only the Arduino by USB. The relay must remain off during the three-second
   boot safety delay.
2. Simulate “full” using the sensor (or a safe 0/5 V test signal matching the selected
   polarity). Serial Monitor must say `IDLE_FULL`; the relay must be off.
3. Simulate “not full.” After the 750 ms filter, it must say `FILLING`; the relay may
   click on.
4. Simulate “full” again. It must immediately return to `IDLE_FULL` after filtering
   and the relay must click off.
5. For a practical timeout test, temporarily set `MAX_FILL_TIME_MS` to `15000`. Leave
   the input “not full”; after 15 seconds it must say `LOCKOUT_TIMEOUT` and turn off.
   Press and hold the `D4` reset button for two seconds to clear the latch.
6. Restore the intended timeout, upload again, disconnect USB power, and only then
   complete the enclosed 24 V AC loop.

Never trust the controller unattended until it has passed repeated wet tests. A more
dependable installation adds an independent, normally closed high-high float switch
in series with the valve circuit, a leak tray sensor, and plumbing overflow. Software
and a single sensor are not adequate protection against flooding.

## Behavior and limitations

* Sensor changes must remain stable for 750 ms, reducing slosh-induced relay chatter.
* The valve is off at boot and while the input settles.
* Exceeding the configured fill time closes the valve and latches a fault.
* Holding the reset button for two seconds clears the timeout; the timer will protect
  the next attempt again.
* With only one upper sensor, the controller refills as soon as that point becomes
  uncovered. Add a lower “start” sensor later if you want a larger refill range.
* No personal data, network connection, cloud service, or persistent storage is used.

## Local logic test

The controller state machine is standard C++ so its critical transitions can be
checked without Arduino hardware:

```bash
g++ -std=c++17 -Wall -Wextra -pedantic tests/controller_test.cpp -o /tmp/controller_test
/tmp/controller_test
```

