# KI 203 web demo for XIAO ESP32-S3 / ESP32-C3

Drives a Bendix/King KI 203 VOR/LOC indicator from a phone or PC browser: needle, TO/FROM,
NAV flag, VOR/localizer mode and panel light. Bench use only, not for an aircraft.

## How it works

The KI 203 has its own VOR/LOC converter, so the needle is not driven with a DC voltage.
The ESP32 plays the audio "composite" that a NAV receiver would send to pin Y:

| Mode | Composite on pin Y | Level | Pin K |
|---|---|---|---|
| VOR | 30 Hz tone + 9960 Hz subcarrier, FM ±480 Hz at 30 Hz. Phase between the two 30 Hz signals = radial | 0.500 Vrms (2 Vpp) | open |
| LOC | 90 Hz + 150 Hz. The amplitude difference moves the needle | 0.333 Vrms | grounded |

In VOR mode the needle shows *OBS knob minus radial*. The knob is mechanical and the ESP32
cannot read it, so you tell the web page which course is set (or use **Set OBS to radial**).

## Parts

- XIAO ESP32-S3 or C3 with its WiFi antenna attached. The same code and pins work on both.
- PCM5102A I2S DAC breakout (often sold as GY-PCM5102).
- 12 V DC supply, ideally current limited. The KI 203 needs up to 75 mA, its lights about 200 mA more.
- 2N3904 or BC547, resistors 1 k, 4.7 k, 10 k.
- Optional for dimming: logic-level N-MOSFET (AO3400, IRLZ44N), 100 ohm, 100 k.
- Mating connector: Positronix GMCT41F0N00VL or Winchester MRAC41SNVL, contacts KPN 030-01077-0000
  (solder) or 030-01080-0000 (crimp). For a bench test, single insulated female contacts are
  enough. Measure your pin diameter first: this connector family exists with 1.02 mm and 1.57 mm pins.

## Wiring

![Wiring](wiring.svg)

**Upper and lower case are different pins.** The manual underlines the lower-case ones.

| KI 203 pin | Function | Connect to |
|---|---|---|
| **b** (lower case) | Power, +11 to +33 V | +12 V |
| **V** (upper case) | Ground | Common ground |
| **Y** | Composite input | DAC left output through 1 k |
| **K** | ILS energize | Collector of the NPN |
| **D** | Lights + (14 V) | +12 V |
| **B** and **E** | Joined for 14 V lighting | MOSFET drain, or ground for always on |

Pin K must not go straight to the ESP32: the KI 203 pulls it up to about 9 V internally.

DAC board: SCK to GND, solder jumpers 1 = L, 2 = L, 3 = H, 4 = L. Many boards ship without them
bridged and then stay silent.

### Find the pins before applying power

The manual does not say which side its connector drawing (IM figure 2-1) is seen from. Check with an ohmmeter,
unpowered: **L, P, T, W and V are all connected to the case.** L, P, T, W are four neighbours in
one outer row, V is in the opposite outer row. If your count matches that, the orientation is right.

## First start

1. Connect only **b** and **V**, set the current limit to 100 mA, switch on 12 V.
   Expect under 50 mA, **9.0 V on pin Z** and **4.5 V on pin S** (upper case). The NAV flag stays visible.
2. Arduino IDE: install the *esp32* board package (3.3 or 4.0), choose **XIAO_ESP32S3** or
   **XIAO_ESP32C3**, open `ki203_demo/ki203_demo.ino`, upload. No extra libraries.
3. With the DAC wired to the XIAO but **Y and K not yet connected**, join WiFi **KI203-DEMO**
   (password `ki203demo`) and open <http://192.168.4.1>. To use your home WiFi, edit `ki203_demo/config.h`.
4. Open *Calibration*, start the 90 Hz test tone and measure AC volts from the 1 k resistor to
   ground. Set the gain for **0.250 V**, press *Save calibration*, turn the tone off.
5. Power off, connect **Y** and **K**, power on. Choose VOR. After a few seconds the flag disappears.
6. Turn the OBS knob until the needle centers with FROM. The card should show the radial on the page.
   If it is off by a few degrees, use *Radial trim*. If TO and FROM are swapped, set the trim to 180.

## Without a DAC

Set `AUDIO_OUT` to `AUDIO_PDM` in `ki203_demo/config.h`. Pin D5 then outputs the signal directly:

```
D5 ---[ 1 k ]---+---[ 1 k ]--- KI 203 pin Y
                |
              10 nF
                |
               GND
```

Step 4 is then mandatory, because the voltage depends on the 3.3 V rail and is not exactly known.

## If something is wrong

| Symptom | Check |
|---|---|
| Flag never disappears in VOR | Level (step 4), DAC jumpers, common ground, pin K must be open |
| Works in LOC, not in VOR | The 9960 Hz part is missing: bad filter value, or the KI 203 discriminator is out of tune |
| Works in VOR, not in LOC | Transistor on pin K |
| Needle offset in VOR / LOC | Radial trim / R102 behind the upper right front screw (IM 2.4.1.9) |
| Page says no connection | WiFi antenna, or the phone switched back to mobile data |

Do not touch the KI 203 trimmers until the generator level is confirmed.

## Tests

`python3 ki203_demo/test/check_signal.py` (g++ and numpy) demodulates the generated signal and compares it
with the maintenance manual. HTTP API: `GET /api/state`, `POST /api/set` with e.g. `radial=90`.
