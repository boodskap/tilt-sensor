# Tilt Sensor

A small solar sensor that you can print and build yourself. It feels which way is down, and tells you when a rack, pole, mast or slope has slowly leaned away from where it stood.

![The solar case on its stiff mount, held to a steel pole by two steel bands](docs/images/on_a_pole.png)

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes.

## What it does

- **Measures the change since you fitted it.** You set the zero once, and it reports how far the thing has tilted since then, in hundredths of a degree.
- **Warns when a tilt lasts.** At first it warns at 1.0°, after about five minutes. A gust, a knock or a passing lorry is over by then.
- **Averages out swaying.** Each look takes the average of eight seconds.
- **Checks itself.** After a start and once a day the tilt chip pushes its own moving parts and sees whether they move. A broken chip or wire shows as a fault, never as "all is well".
- **Runs on sunlight.** By our calculation the battery alone lasts about [five months](#battery).
- **Uses the home receiver or LoRaWAN.** It reports to the [LoRa Receiver](https://github.com/boodskap/lora-receiver), which can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform, or to a LoRaWAN gateway. You can switch later without opening it.

**Where it can help:** warehouses (pallet racks), telecom and lighting (masts and lamp posts), farms (trellis and tank stands), building sites (hoardings and temporary posts), roads and railways (signs, retaining walls), and mines and hillsides (stakes in a slope).

```mermaid
flowchart LR
  P[Pole, rack or slope] --> T[Tilt chip in the mount]
  T --> S[Solar case]
  S -- LoRa --> R[Receiver]
  S -- LoRaWAN --> G[Gateway and network server]
  R -- Wi-Fi --> B[Boodskap]
  G --> B
```

> [!CAUTION]
> **This is an early hint for people, not a safety device.** A warning takes minutes, and a message can be late or lost. Things can also collapse without tilting first. Do not use it on a crane, a lift or any machine as a limit, an emergency stop or a load indicator. It does not replace a certified alarm, a landslide warning system, or inspection by a qualified person. Nobody may stay near a rack, mast or slope because this sensor is quiet. It is not made for places with explosive gas or dust.

## Contents

[How it fits together](#how-it-fits-together) · [How exact it is](#how-exact-it-is) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Putting it together](#putting-it-together) · [Fitting it](#fitting-it) · [Setting the zero](#setting-the-zero) · [Readings and settings](#readings-and-settings) · [LoRaWAN](#using-a-lorawan-gateway) · [Battery](#battery) · [Limits](#limits) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the tilt sensor on a pole: the solar case on top, and the tilt board in a pocket of the mount below it](docs/images/cutaway.png)

![Exploded view of the tilt sensor with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified, and the wires and the antenna are not shown.

**The tilt board is clamped to the mount, not to the case.** Nothing soft lies between it and the pole, so a warm or loose case does not move the reading.

![The open pocket in the mount, with the tilt board under its clamp](docs/images/pocket.png)

## How exact it is

Heat is what limits a tilt sensor outdoors. The chip's zero moves a little when it warms up, and that looks the same as a real tilt.

| What moves the reading | How much |
|---|---|
| The chip's drift, from its data sheet: at most 0.15 mg for each °C on each axis | 0.0086° for each °C |
| The same over a 40 °C change, worst case, one axis | 0.34° |
| The same, both axes at their worst together | 0.49° |
| The mount bends when the sun warms one side, our rough estimate | 0.03 to 0.04° |
| The mount's slow creep in ten years, simulated | about 0.01° |
| **First warning limit** | **1.0°** |

So the first limit is about twice the worst drift. Most chips should do much better than the worst case, but we have not measured any. **Below 0.5°, expect false warnings from heat.** To use a smaller limit, watch your own sensor for some weeks and compare `tilt_change` with `temperature` first.

For scale: a 10 m mast that leans by 1° has moved about 17 cm at its top.

**Why this chip:** the ADXL355 drifts far less with heat than usual motion chips. We compared it with two others. The Murata SCL3300 is easier to use, but its zero may move by about 0.57° over its temperature range, and it uses six times the current or more. The ST IIS2ICLX is better still on paper, but we found it only as a bare chip.

## Parts and cost

About **₹7,000** for one hand-wired sensor, before delivery. The tilt board is more than half of that. Prices were seen in December 2026, and those marked "est." are our estimates. The receiver is separate and costs about ₹3,100. One receiver serves all your sensors.

| Part | About ₹ |
|---|---|
| Tilt board: Analog Devices **EVAL-ADXL355-PMDZ**. Mouser India had 1,303 in stock at this price, and DigiKey India asked ₹3,889 with none in stock. We saw both in search results, because their pages did not open for us, so check them | 4,385 |
| Seeed XIAO nRF52840 with Wio-SX1262 radio and antenna, sold as a kit ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1,519 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 25 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 3 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 15 |
| Two resistors 4.7 kΩ | 4 (est.) |
| About 380 g of ASA filament | 380 (est.) |
| Screws, see below, and two stainless steel bands or four 5 mm screws | 180 (est.) |
| Thin wire, heat-shrink tube, neutral-cure silicone, foam tape, cable ties | 100 (est.) |

**Stainless screws**

| Screw | Number | Where |
|---|---|---|
| M2.5 × 10 mm, pan head | 8 | 4 for the hood, 4 for the board clamp |
| M2.5 × 12 mm, countersunk, with nuts | 4 | Sunshade |
| M2.5 × 14 mm, pan head | 3 | Tray |
| M2.5 × 20 mm, countersunk | 4 | From below, through the mount into the case |

## Printing

> [!TIP]
> Measure the tilt board, the solar panel and the battery before you print, because sellers do not state every size. The clamp holds the tilt board by its four corners, for a board of about 25.4 × 25.4 mm. We took its shape from the maker's description and the usual form of such boards.

Print in ASA, which stands the sun, with a 0.4 mm nozzle and 0.2 mm layers. The files already lie the right way up and need no supports by our check. The mount has a few tiny ledges in its pocket, 13 mm² in all, that may come out a little rough. PLA softens in the sun.

| File in [`hardware/stl`](hardware/stl) | Copies | Walls, infill |
|---|---|---|
| `tilt_mount` | 1 | **8, 100%** |
| `board_clamp` | 1 | 4, 100% |
| `case_base`, `tray`, `hood`, `sunshade`, `wire_sleeve` | 1 each | 4, 30% |
| `spacer_print_4` | 4 | 4, 100% |

Do not save filament on the mount. It must be stiff, and the [strength figures](#limits) are for a solid one. [`all_printed_parts.3mf`](hardware/all_printed_parts.3mf) is a ready plate with everything. A slicer may not take the walls and infill from it, so check them. [`tilt_sensor.step`](hardware/tilt_sensor.step) is for changing the parts in a CAD program.

## Wiring

The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end |
| Heat switch, second leg | 1N4733A zener, striped end |
| 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end | GND |
| Panel − | GND |
| Battery +, through the plug | XIAO BAT+ pad |
| Battery −, through the plug | XIAO BAT− pad |
| Tilt board pin 1 (CS, here the clock) | D6, and through 4.7 kΩ to 3V3 |
| Tilt board pin 2 (MOSI, here the data) | D7, and through 4.7 kΩ to 3V3 |
| Tilt board pins 3 (MISO), 4 (SCLK) and 5 (GND), joined | GND |
| Tilt board pin 6 (VDD) | 3V3, **never 5V** |

Joining pins 3 and 4 to GND puts the chip into its two-wire mode (I2C). Find pin 1 by the marks on your board. Pins 7 to 12 stay empty.

> [!IMPORTANT]
> **Cut the XIAO's D0 pin before you join the two boards.** This sensor does not use D0, but the radio board has a 10 kΩ resistor and a button on it. The cut is the same habit in all our sensors.
>
> 1. With the USB socket at the top, D0 is the first pin on the left. Cut it flush with its black strip, so that it cannot enter the radio board.
> 2. Join the boards. With no battery and no USB, measure between D0 and 3V3. If the meter shows about 10 kΩ, the pin still touches.

The radio board uses D1 to D5 and D8 to D10, so leave those free. The BAT pads are under the XIAO: solder that lead before the radio board covers them.

## Circuit board

The pictures of the board are [at the top of this page](#tilt-sensor).

The board replaces the wiring above. The radio boards and the tilt board are the same bought ones, and the program does not change. You can still build the sensor by hand instead.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/tilt_sensor_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

**What it adds to the hand wiring:** a transistor that keeps a reversed battery away from the XIAO, and three small capacitors at the supplies. The two 4.7 kΩ resistors are on the board. D0 is not joined to the radio board here, so **the XIAO's D0 pin stays uncut**.

| Plug | Socket on the board | What goes there |
|---|---|---|
| BATTERY | JST PH, 2 pins | The cell. Check its plus and minus with a meter all the same |
| SOLAR | JST XH, 2 pins | The panel |
| HEAT SW | JST XH, 3 pins | The heat switch, on the outer two pins |
| TILT | JST XH, 4 pins | Four wires to the tilt board: **3V** to pin 6, **G** to pins 3, 4 and 5, **CL** to pin 1, **DA** to pin 2 |

The files are in [`hardware/pcb`](hardware/pcb): a KiCad 9 project, a 3D model, and in [`fabrication`](hardware/pcb/fabrication) the files for the board maker, the parts list, the [schematic](hardware/pcb/fabrication/tilt_sensor_schematic.pdf) and the [assembly drawing](hardware/pcb/fabrication/tilt_sensor_assembly_drawing.pdf).

**To order,** send `tilt_sensor_gerbers.zip`: 2 layers, 1.6 mm thick, lead-free finish. The parts list has no shop numbers, because we could not check them. The cost of the board is not in the table above.

**To put it together:**

1. Solder the small parts, or have the board maker do it. Then solder the four sockets.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Put the XIAO on with these wires through the two inner holes, plus to plus. Check that they touch nothing else, and solder the 14 pins and the two wires.
3. Solder two rows of 7 pins for the LoRa board, and plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. Cut all pins under the board as short as you can, 2 mm at most. With a meter, check that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
5. Power it from USB first, without the battery, and load the program.
6. **Stick insulating (Kapton) tape over the steel heads of the tray's screws.** Two of them are under the board, and on the computer the nearest pins pass them by only about 0.3 mm. A pin that touches one could cause a short circuit.
7. Lay the board on the tray on 2.5 mm thick foam tape that does not conduct. There are no screws, because the battery is right below. Don't use cable ties: the tray's slots can't hold this board, and a tie over the battery would take the room it needs to swell.
8. Stick a pad of soft foam, about 10 × 15 mm, on the flat top of the LoRa board, between its two rows of pins and clear of the sunshade's nuts. The closed hood presses on it and keeps the board down. By our sizes the gap is 5.7 mm, so use a pad about 7 mm thick, but measure yours. It should touch lightly.
9. Unplug the USB cable, check the battery's plus and minus with a meter, and plug it in.

On the computer the board fits the case without touching anything. Measure your radio boards before you order, because the height of their sockets (8.5 mm) and their thickness (1.2 mm) are our estimates.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/tilt_sensor`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

The light on the XIAO blinks green once when the radio works, and red five times when it does not.

## Putting it together

First load the firmware and try everything on the table. **Finish all the soldering before the battery goes into the case.** If you have to change the plug on the battery, cut and join one wire at a time, so that the two never touch.

1. **Solder four thin, flexible wires** of about 15 cm to the tilt board's pins, and join pins 3, 4 and 5 there. Put heat-shrink tube over each joint. Push-on plugs do not fit, because the pocket leaves only about 11 mm beside the pins.
2. **Clamp the tilt board** into the mount's pocket: chip up, pins toward the open end. It rests on four pads. Screw the clamp down with four M2.5 × 10 mm screws, evenly and only hand-tight. The board must not rock or bend.
3. **Lead the wires** up through the hole in the case base. Lay them loosely in the pocket, so that they do not push on the board. Keep the small hole in the pocket's floor open, because it lets damp air out.
4. **Screw the base to the mount** from below, with four countersunk M2.5 × 20 mm screws. The case closes the pocket. Run a thin line of silicone round the joint to keep rain out.
5. Lead the wires up through the tray's opening. Hand-wired: strap the two radio boards to the tray with a cable tie through the two slots beside them. Leave the two slots at the other end empty, because they are over the battery. Finish all the wiring with the battery out of the case and unplugged.
6. Tape the battery to the base with the heat switch touching it, then screw the tray over them with three **M2.5 × 14 mm** screws. Shorter ones barely grip, and the boards could then shift onto the battery.
7. Stick the antenna flat inside the hood, on the long wall that will be **away from the pole**. The mount keeps it about 85 mm from the steel, which does the radio the least harm by a rule of thumb.
8. Screw the sunshade to the hood through the spacers, with four countersunk M2.5 × 12 mm screws and nuts, and lead the panel's wires down through the sleeve. Bond in the panel, and seal its edge, the sleeve and the screws with silicone.
9. **Check the battery's plus and minus with a meter before you plug it in.** They must match the XIAO's battery wires, because JST plugs are sold with either wire order, and the wrong one can destroy the board. Then plug it in and close the hood with four M2.5 × 10 mm screws. A thin screwdriver reaches the two back screws through the two holes in the mount's plate, so do this before the mount goes on the pole.

**Test it on the table.** Stand it upright and look at the receiver's page. Set `zero_again` to 1, tip the sensor by a few degrees with a wedge, and leave it there. The warning should come after about five minutes, and `tilt_change` should show the wedge's angle. Tip it toward each side in turn, see whether `lean_x` or `lean_y` changes and which way, and mark that on the mount. We could not confirm how the chip's arrows lie on this board.

## Fitting it

> [!WARNING]
> - Ask the owner of the rack, pole, mast or land first.
> - Do not climb for it. Work at height is for people who are trained and secured, and antennas on a mast must be switched off by their operator first.
> - Stay away from poles that carry electric lines. Do not fit it to something that already leans or looks damaged: keep people away and call someone qualified.

**The reading is only as good as the mount.** It must sit on something stiff that moves with what you watch, and not on a cover, a sign or a cable tray.

| Where | How |
|---|---|
| Round pole, pipe or mast, from 48 mm | Two stainless steel bands up to 13 mm wide, one through the upper slots and one through the lower. **Always both.** The channel in the back sits on the pipe |
| Wall or wide flat post | Four 5 mm screws, with plugs that suit the wall |
| Pallet rack | On an upright, above the reach of forklifts, with two bands. **Do not drill a rack:** that weakens it, and usually needs the maker's agreement. We checked the bands on a round pipe only |
| Slope | On a 1½ inch steel pipe (48.3 mm), about 1.2 m long and driven in firmly for most of its length. Ask first what is buried there. The pipe shows how the top layer of ground turns, and not a slide that is deeper than the pipe |

1. Put it where the panel gets some hours of sun. In India that is the **south side** of a pole. Turn the case's far side toward the receiver if you can.
2. Hold the sensor in place and check the signal on the receiver's page before you fix it.
3. Keep it roughly upright, with the panel on top. It need not be exact, because you set the zero afterwards.
4. Tighten the bands or screws until nothing moves when you push the case, and secure them against loosening. Do not put it where it could fall on somebody.

## Setting the zero

1. Let the sensor settle on its mount for a day.
2. Choose a calm, cloudy hour or early morning, with a temperature near the middle of the year's range. The drift then goes both ways from there and stays smallest.
3. On the receiver's page, set `zero_again` to a number that it did not have before, such as 1, then 2 the next time.
4. The setting arrives with the sensor's next report, up to half an hour later. Check that `tilt_change` is then near 0.

Until you do this, the zero is exactly upright, so a sensor that was fitted a little askew may warn at once. The zero is kept when the sensor restarts or the battery is changed. Write down the date, and the `tilt` at that time. **A new zero hides everything that tilted before it,** so never set it just to end a warning. Look for the reason first.

`zero_again` = 0 goes back to exactly upright as the zero.

## Readings and settings

Set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The sensor has its own card there. It reports at once when the warning or a fault comes or goes, and otherwise every half hour.

| Reading | Meaning |
|---|---|
| `tilt_change` | Degrees between now and the zero, in any direction |
| `alarm` | Whether the change has been over the limit for long enough. The receiver warns when this says yes |
| `sensor_fault` | The tilt chip does not answer or failed its own test three times. No angle is sent then |
| `tilt` | Degrees from exactly upright |
| `lean_x`, `lean_y` | The change split into two directions, with plus and minus |
| `temperature` | Inside the mount, only good to a few degrees. It is there to compare the drift with |
| `battery_mv`, `charging`, `battery_low` | Its battery |

It cannot feel a turn about the upright axis, like a signpost that twists.

| Setting | First value | Meaning |
|---|---|---|
| `period_s` | 1800 | Seconds between reports when nothing happens |
| `high_tilt` | 100 | Warn from this change on, in hundredths of a degree. 100 is 1.0° |
| `alarm_delay_min` | 3 | Minutes that the tilt has to last. At least three looks must agree, whatever you set |
| `zero_again` | 0 | A new number makes the present position the zero. 0 is exactly upright |

The sensor looks every two minutes, and every half minute once something may be changing. A warning ends when the change has been under four fifths of the limit for as long.

Change the settings on the receiver's web page, over LoRaWAN, or by USB: connect the XIAO, open the Arduino IDE's Serial Monitor with line ending "New Line", and type `help`. A setting sent by radio arrives with the sensor's next report.

**Silence is not good news.** The receiver shows when a sensor has not reported for a long time. Go and look then.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The firmware is set to India's IN865 band.

1. Over USB, type `show` to see the DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4, and then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks.
3. To change a setting, send a downlink on port 1, such as `{"high_tilt": 150}`. `{"link": "receiver"}` goes back to the home receiver.

LoRaWAN allows only a little sending each hour, so a warning can be late when the link is weak.

## Battery

**Expected life without any sun: about five months.** This is a calculation and not a measurement, from about 400 usable mAh:

| Use | mAh a day |
|---|---|
| The cell's own loss | 0.5 |
| Sleeping | 0.6 |
| The tilt chip at rest | 0.5 |
| A look every two minutes | 0.4 |
| 48 reports | 0.5 |
| **Together** | **about 2.5** |

Sums like these tend to be hopeful, and heat and a weak radio link shorten the life. The panel gives up to 60 mA, so an hour of good sun should be far more than a day's use. Below 3.55 V the receiver says that the battery is low, and below 3.3 V the sensor stops measuring until the sun is back.

Solar charging stops while the battery is above 40 °C, which on a hot day can mean that it charges only in the morning and evening. To charge by hand, take the hood off and use the XIAO's USB-C socket, indoors. The heat switch does not act on USB charging.

> [!WARNING]
> - Do not use a swollen, dented, wet or unprotected cell.
> - Do not charge below 0 °C. The heat switch does not protect against cold.
> - In full summer sun, measure the temperature inside the case before you leave it there for good. Lithium cells usually must not get hotter than 60 °C.

## Limits

- **Slow changes only.** It looks every two minutes, and a warning takes about five. A sudden fall is over before that.
- **One place only.** It feels the tilt where it sits. A rack can buckle lower down, and a slope can slide without turning.
- **Heat** moves the reading, see [How exact it is](#how-exact-it-is).
- **Strong shaking** beside a machine or a railway can add an error that we have not measured.
- **No receiver, no message.** Messages need the receiver, its power and your internet.
- **Rain.** The case sheds rain but is not sealed against standing water or a pressure washer.
- **Strength is simulated, not a physical test.** We pushed the case on a computer with 100 N (about 10 kg), for a solid ASA mount at 60 °C. The goal was twice the strength it needs:

  | Mount | Pushed down | Pulled away from the post | Pushed sideways |
  |---|---|---|---|
  | On four screws | 10.8 | 3.2 | 4.1 |
  | On two bands round a pipe | 8.0 | 3.1 | 3.4 |

  A poor print could already break at about that pull. Its own weight for ten years came out far above the goal. The bands, the screws and what they are fixed to were not checked, nor was the shaking of a mast in the wind over years.
- **Lightning.** A mast near a storm can destroy the electronics. There is no protection against that.
- **Readings to the home receiver** are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the tilt sensor and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 245 x 225 x 140 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

**Untested so far:** the print, the wiring, the tilt board's exact shape and arrows, the radio range beside steel, the drift with heat, the battery life, rain, summer heat, and years of wind.

**What to improve**

- Measure the drift of every unit in a climate chamber, from −10 to 60 °C, and correct it in the program. This is the biggest step toward a limit below 0.5°.
- Compare the sensor with a known angle, such as a sine bar, and state its error.
- Put the bare ADXL355 or a true inclinometer chip on a small board of its own, screwed to a metal foot, in place of the bought board.
- An aluminium mount, which neither creeps nor softens, with a moulded case, a gasket, a vent and a cable gland.
- Shake tests for masts, and fatigue tests of the mount and the bands.
- Several sensors on one mast or slope that are judged together. A single limit from one place says little.
- A cell for high temperatures, or lithium iron phosphate, and a charger with a temperature sensor.
- A different key in each unit, set at the factory, and encryption on the home link too.
- Software updates by radio or Bluetooth, and a test jig for the production line.

**What to look at for approval** (a starting point, not legal advice, so ask a test laboratory)

| For | Look at |
|---|---|
| Radio in India | Equipment Type Approval (ETA) from the WPC wing |
| Battery in India | BIS registration, IS 16046, which follows IEC 62133 |
| Sending batteries | UN 38.3 |
| Rain and dust | IEC 60529 for the IP rating |
| Heat, shaking and shock | The IEC 60068-2 tests |
| Europe | CE marking under the Radio Equipment Directive, with EN 300 220 for this kind of radio |
| Pallet racks | EN 15635 for their use and inspection. This sensor does not replace the inspections |
| Any use as a safety function | IEC 61508, or ISO 13849 for machines. This design does not claim to meet them |

## In this repository

| Folder | What is in it |
|---|---|
| [`hardware`](hardware) | STL, 3MF and STEP files, and the source of the 3D model in `source` |
| [`hardware/pcb`](hardware/pcb) | The circuit board, not made or tested yet. `board.py` is the short description that the KiCad files were made from |
| [`firmware/tilt_sensor`](firmware/tilt_sensor) | The program. `tilt_math.h` has the angles and the warning, and `tilt_chip.h` reads the chip. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has the MIT license too.
