# Plant Waterer

A small solar unit that you can print and build yourself. It stands in a pot, measures the soil, and gives a limited amount of water from a small container when the soil is dry. It reports by LoRa to a [home receiver](https://github.com/boodskap/lora-receiver) or to a LoRaWAN gateway, and the receiver can pass the readings on to [Boodskap](https://boodskap.io), an IoT platform.

![The plant waterer in its pot, with the hose peg and the water container](docs/images/hero.png)

![Top and bottom of the circuit board](docs/images/pcb.png)

![The board with the radio boards on it](docs/images/pcb_assembled.png)

> [!NOTE]
> This is an open-source prototype, shared for you to build, learn from and improve. The programs are tested on a computer, and trying them on real boards is the next step. Please review the design for your own needs and use it at your own discretion. If you build one, we'd love to hear how it goes. Companies are welcome to take it further: see [To make this a product](#to-make-this-a-product).

## What it does

- **Measures before it waters.** It waters only when two readings in a row say that the soil is dry. Then it waits an hour for the water to spread, and looks again.
- **Limits the water.** One dose is 10 seconds of pumping, about 140 ml. No setting can pass 30 seconds at a time, or 60 seconds in 24 hours, which is about 0.8 litres.
- **Can only empty a small container.** It is not connected to a tap or a tank. If the pump's switch ever sticks on, 2 to 3 litres can run out, and no more.
- **Stops when watering does not help.** If two doses in a row leave the soil as dry as before, it stops and warns you. The container may be empty, the hose may have slipped off, or the probe may have moved.
- **Runs on sunlight and 3.7 volts.** A 68 × 37 mm solar panel charges a 500 mAh lithium battery inside.
- **Works with the home receiver or LoRaWAN,** and takes its settings by radio.

```mermaid
flowchart LR
  A[Plant waterer] -- LoRa --> R[Home receiver]
  B[Other sensors] -- LoRa --> R
  C[Plant waterer] -- LoRaWAN --> G[Gateway and network server]
  R --> D[Display and web page]
  R -- home Wi-Fi --> S[Boodskap]
  G --> S
```

## Contents

[How it fits together](#how-it-fits-together) · [How it keeps the water in check](#how-it-keeps-the-water-in-check) · [Parts and cost](#parts-and-cost) · [Printing](#printing) · [Wiring](#wiring) · [Circuit board](#circuit-board) · [Loading the firmware](#loading-the-firmware) · [Assembly](#assembly) · [Setting it up](#setting-it-up) · [LoRaWAN](#using-a-lorawan-gateway) · [Limits and cautions](#limits-and-cautions) · [Packaging](#packaging) · [To make this a product](#to-make-this-a-product)

## How it fits together

![Cutaway of the plant waterer in a pot, beside its water container](docs/images/cutaway.png)

![Exploded view of the plant waterer with every part named](docs/images/exploded.png)

The pictures are drawn from the 3D model. Small details on the bought boards are simplified, and the pump's two wires are left out: they run from the case, through the lid gland, to the pump.

## How it keeps the water in check

| If this happens | This is meant to stop the water |
|---|---|
| The program hangs, crashes or restarts while pumping | The pump runs only while the program keeps switching pin D7 on and off. A capacitor blocks a steady level, high or low, so the pump stops within about 0.2 seconds (calculated) |
| It restarts again and again | Every dose is written to the flash memory before the water flows, and counts in full. After a restart it still counts towards the day's limit and the hour of waiting |
| The clock stops | The pump's switching is counted too, and the count ends the dose |
| The battery is weak | No dose below 3.6 V, and a running pump stops below 3.3 V. If the battery cuts out, the pump has no power either |
| A probe wire breaks, or D0 was not cut | No water, and `sensor_fault` is reported |
| The probe is out of the soil | It reads drier than your dry soil. If the difference is over 150 mV, no water and `sensor_fault`. If it is less, two doses at most, then it stops |
| The container is empty or the hose is off | Two doses, then it stops and reports `water_low` |
| The pump's transistor fails and stays on | **With the hand wiring, nothing in the electronics stops this.** The container runs empty, so keep it small. The [circuit board](#circuit-board) has a second transistor in series that still stops it, but it does not notice that one has failed |
| The water could run on by itself, as a siphon | The hose ends higher than the water, and a small hole in the hose under the lid lets air in |

The first seven were tried on a computer with a pretend pot, except the times of the electronics, which are calculated, and the battery's own cut-off. None were tried with real parts.

## Parts and cost

One unit costs about **₹2,190** in electronics, plus about ₹930 for the case, the container and assembly, before delivery. The [receiver](https://github.com/boodskap/lora-receiver#parts-and-cost) costs about ₹3,100 and serves up to 64 sensors. These are Indian shop prices seen in December 2026, so check them before you order.

| Part | Qty | About ₹ |
|---|---|---|
| **Electronics** | | **2,187** |
| Seeed XIAO nRF52840 with Wio-SX1262 kit, antenna included ([Robocraze](https://robocraze.com/products/seeed-studio-xiao-nrf52840-module-wio-sx1262-kit-for-meshtastic)) | 1 | 1,519 |
| Capacitive soil moisture sensor V2.0, 98 × 23 mm ([Robocraze](https://robocraze.com/products/analog-capacitive-soil-moisture-sensor)) | 1 | 51 |
| Mini submersible pump, DC 3 to 6 V, 80 to 120 L/h, up to 220 mA ([Robocraze](https://robocraze.com/products/water-pump)) | 1 | 47 |
| LiPo cell 503035, 3.7 V 500 mAh, with protection board (price of a similar cell) | 1 | 299 |
| JST plug and socket with wires, 2-pin ([Probots](https://probots.co.in/jst-sm-2-pin-connector-pair-15cm-wire.html)) | 1 | 39 |
| Solar panel, 5 V 60 mA, 68 × 37 mm ([iFuture](https://ifuturetech.org/product/0-3w-5v-60ma-solar-panel-with-wire/)) | 1 | 75 |
| KSD9700 heat switch, 40 °C, normally closed ([iFuture](https://ifuturetech.org/product/ksd9700-250v-5a-plastic-thermostatic-temperature-switch-nc-40-c/)) | 1 | 25 |
| AO3400A MOSFET, SOT-23 ([pack of 5](https://www.electroncomponents.com/ao3400a-n-channel-mosfet-sot-23)) | 1 | 18 |
| PTC resettable fuse, 500 mA hold, 30 V ([Hubtronics](https://hubtronics.in/rhef050)) | 1 | 7 |
| 1N5819 Schottky diode ([Quartz Components](https://quartzcomponents.com/products/1n5819-shottky-barrier-diode)) | 4 | 12 |
| 1N4733A zener diode, 5.1 V 1 W ([pack of 5](https://www.electroncomponents.com/5V1-Zener-Diode-1W-IN4733)) | 1 | 15 |
| S8550 or BC327 transistor; resistors 1 kΩ (2) and 100 kΩ (2) | | 20 (est.) |
| Ceramic capacitors 1 µF (2) and 100 nF (1), SOT-23 adapter board, perforated board 32 × 24 mm | | 60 (est.) |
| **Case, water and assembly** | | **about 930 (mostly est.)** |
| ASA filament, about 125 g | | 140 |
| Opaque food container with a lid, 2 to 3 litres, low and wide | 1 | 150 |
| Soft hose, 6 mm inside and 8 mm outside, about 1 m, and two-core cable for the pump, up to 4 mm thick | | 85 |
| Clear two-part epoxy, 26 g ([Paint N Hardware](https://paintnhardware.com/epoxy-adhesives/950-araldite-klear-26g.html)) | 1 | 135 |
| M2.5 screws: 4 countersunk × 10 mm (holder), 4 pan head × 10 mm (hood), 3 pan head × 14 mm (tray), 4 countersunk × 12 mm with nuts (sunshade). M3 × 12 mm with nuts: 2 (lid gland) | | 120 |
| Neutral-cure silicone, clear varnish, foam tape and soft foam, insulating tape, cable ties, glue-lined heat shrink, thin wire | | 300 |

- **Probe:** look for the **TLC555** timer chip on it. Boards with an NE555 may not work from 3.3 V.
- **Container:** opaque, so that no algae grow, and low enough that the water always stays below the end of the hose.
- **MOSFET:** use the AO3400A or another that is rated for a gate voltage of 2.5 V. Common ones such as the IRF520 will not switch on properly here.

## Printing

Print [`00_fit_gauge_print_first.stl`](hardware/stl/00_fit_gauge_print_first.stl) before anything else. The probe should slide through its narrow slit, a stake through its other opening, and the pump's cable through the round hole. The sizes came from sellers' pages, so yours may differ.

The STL files in [`hardware/stl`](hardware/stl) are already turned the right way up, and nothing needs supports. [`all_printed_parts.3mf`](hardware/all_printed_parts.3mf) holds a whole set, without the gauge.

| File | Copies | Walls, infill |
|---|---|---|
| `probe_holder`, `lid_gland` | 1 each | 4, 40% |
| `stake_print_2` | 2 | 4, 100% |
| `hose_peg` | 1 | 4, 100% |
| `base`, `sunshade` | 1 each | 4, 30% |
| `hood` | 1 | 4, 20% |
| `tray` | 1 | 3, 40% |
| `spacer_print_4` | 4 | solid |
| `wire_sleeve` | 1 | solid |

Use ASA, because the unit stands in the sun. Use a 0.4 mm nozzle and 0.2 mm layers. Print the stakes and the peg lying flat, as they are in the file, or they will snap between the layers. The `base` and the `probe_holder` have a hole for the pump's cable, so the soil sensor's ones do not fit this product. For changes, there are [a STEP file](hardware/plant_waterer.step) and the [parametric source](hardware/source), where `hose_d` fits the peg and the gland to another hose.

## Wiring

> [!WARNING]
> **Cut the XIAO's D0 pin before you join the two boards.** The radio board has a 10 kΩ resistor from D0 to 3V3 and a small button from D0 to GND. With the pin left on, the soil would look drier than it is. The program looks for this and then refuses to water.

Do these in order:

1. Solder the battery lead to the BAT pads under the XIAO, with a second red wire on the plus side for the pump. The radio board covers the pads later.
2. Find D0: it is the first pin on the left with the USB socket at the top. Cut that one pin flush with its black strip, so that it cannot enter the radio board. If the strip is not soldered on yet, pull that pin out of it instead.
3. Solder the probe's signal wire to D0 on the XIAO itself. Leave its other end free for now.
4. Join the boards. With no battery and no USB, measure between D0 and 3V3 with a meter. If it shows about 10 kΩ, the pin still touches the radio board: take the boards apart and cut it shorter.
5. Build the pump switch on the perforated board, then wire the rest.

The diagram is also in [a PDF](docs/wiring_diagram.pdf) for printing.

![Wiring diagram with every part named](docs/images/wiring.png)

| From | To |
|---|---|
| Panel + | Heat switch, first leg |
| Heat switch, second leg | 1N5819, plain end, and 1N4733A zener, striped end |
| That 1N5819, striped end | XIAO 5V |
| 1N4733A zener, plain end, and panel − | GND |
| Battery + and −, through the plug | XIAO BAT+ and BAT− pads |
| Transistor S8550: emitter | XIAO 3V3 |
| S8550: collector | Probe VCC |
| S8550: base | D6 through 1 kΩ, and 3V3 through 100 kΩ |
| Probe AOUT | D0 on the XIAO, **with its pin cut** |
| Probe GND | GND |
| **Pump switch** | |
| D7 | 1 kΩ, then a 1 µF capacitor, then point X |
| Point X | striped end of a 1N5819 whose plain end goes to GND, and plain end of another 1N5819 |
| That other 1N5819, striped end | MOSFET gate, with 1 µF and 100 kΩ from the gate to GND |
| MOSFET source | GND |
| MOSFET drain | Pump − |
| Battery +, after the plug | PTC fuse, then pump + |
| Across the pump | 1N5819 with its stripe to pump +, and 100 nF |

**Never connect D7 straight to the gate.** The pump would still run, but nothing would stop it when the program hangs. The radio board uses D1 to D5 and D8 to D10, so leave those free. Transistor pin orders differ between makers, so check the datasheet for yours.

## Circuit board

The pictures of the board are [at the top of this page](#plant-waterer).

This board can replace the wiring above. The radio boards are the same bought ones, simplified in the pictures, and the program does not change.

> [!IMPORTANT]
> This board has been designed and checked on a computer only. Nobody has made or tested one. Have someone qualified review it before you order it.

**Try its shape on paper first.** Print the [paper template](hardware/pcb/fabrication/plant_waterer_paper_template.pdf) on A4 at 100 % ("Actual size"), check its rulers, stick it on card, cut it out and lay it in the printed case. It shows the outline, the screw holes and the height, not the circuit.

The costs above do not include it. Everything is in [`hardware/pcb`](hardware/pcb): the KiCad 9 project, [the schematic](hardware/pcb/fabrication/plant_waterer_schematic.pdf), [the files for the board maker](hardware/pcb/fabrication/plant_waterer_gerbers.zip), [the parts list](hardware/pcb/fabrication/plant_waterer_parts_list.csv) and the placement file. Order 2 layers, 1.6 mm, with a lead-free finish. Fill in the shop's part numbers yourself, and check each part's direction in the maker's preview.

**What differs from the wiring above**

- **Two transistors in series switch the pump** (Q3 and Q4). Each has its own drive from D7, so if one fails and stays on, the other is meant to stop the pump. Nothing reports the first failure, so the container still has to be small.
- Each drive uses one BAT54S in place of two 1N5819. By calculation the gates reach about 2.5 V or more, and the pump stops within 0.2 seconds, as with the hand wiring.
- A transistor (Q1) protects the XIAO from a reversed battery. Check the plug with a meter all the same.
- The XIAO's D0 does not reach the radio board, so there is no pin to cut. Never plug the two boards onto each other here.
- The plugs below replace the plug pair in the parts list, and no two of them are alike.

| Socket | Type | Wires |
|---|---|---|
| J1 BATTERY | JST PH, 2 pins | + and − as marked |
| J2 SOLAR | JST XH, 2 pins | + and − as marked |
| J3 HEAT SW | JST XH, 3 pins | The heat switch on the two outer pins |
| J4 PROBE | JST XH, 4 pins | V+ to the probe's VCC, OUT to AOUT, G to GND. The last pin is free |
| J5 PUMP | JST XH, 5 pins | Pump + on the two pins marked +, pump − on the two marked −. The middle pin is free |

Fit the pump's and the probe's plugs after their wires have come up through the base, because the plugs do not pass through the holes.

**Building it**

1. Solder the small parts, or have the board maker do it, then the sockets.
2. Solder a short stiff wire to each BAT pad under the XIAO, standing straight down. Plus and minus are marked on the XIAO and on the board. Put the XIAO on with the wires through the two inner holes. Check that they touch nothing else, and solder the 14 pins and the two wires.
3. Solder two rows of 7 pins for the LoRa board. Plug it on **face down, with its button at the end marked BUTTON**. The wrong way round puts the supply on the wrong pins. Fit the antenna.
4. **Cut everything below the board to 2 mm or less, and stick insulating (Kapton) tape over the heads of the tray's three steel screws.** Two of them lie right under the board, and a long pin could touch them and short.
5. Check with a meter that BAT+ and GND, 3V3 and GND, and 5V and GND are not joined.
6. Power it from USB first, without the battery, and load the program. Then unplug USB, check the battery's polarity, and plug it in with the pump in a bowl of water. The pump must stay still. Do the [reset test](#setting-it-up) as well.

Lay the board on the tray on 2.5 mm foam tape that does not conduct. Stick a pad of soft foam, about 10 × 12 mm and 7 mm thick, on the flat top of the LoRa board, between its two rows of pin tips and at the end away from its button. The closed hood then keeps the board down. The pad should only touch the roof lightly: the gap there is 5.7 mm in the model, so measure yours and take foam 1 to 1.5 mm thicker. Use no cable ties for the board, because the tray's slots cannot hold it, and no screws, because the battery is right below. It needs the hood from this repository in its present height (38.4 mm as printed). The one before 25 December 2026, 23:30 India time, was 3 mm lower. Measure your kit before you order: the height of the LoRa board's sockets and the length of its pins are our estimates.

## Loading the firmware

The program loads from the Arduino IDE over USB-C. **Fit the antenna before you power the radio.**

1. In Preferences, add this board address: `https://files.seeedstudio.com/arduino/package_seeeduino_boards_index.json`
2. In Boards Manager, install **Seeed nRF52 Boards**. In Library Manager, install **RadioLib 8.0.0**.
3. Open `firmware/plant_waterer`, choose **Seeed XIAO nRF52840**, and upload. If the port does not appear, press the reset button twice quickly. Do that too when the solar panel is plugged in: to save power the sensor turns its USB part off in the sun, and looks for a computer only every ten minutes. Or unplug the panel first.

**Then give it the key of your home.** Until then it speaks with a key that is published in this repository, so anybody could pose as your sensor. On the receiver's page, open **Add a sensor** and press **Show the line**. With the sensor on USB, open the Serial Monitor, with line ending "New Line", send that line, and close the Serial Monitor again. You can do this now, before you close the case.

Every unit gets this same program: each one takes its own number from its chip. The receiver needs its version from 25 December 2026 or later, to show the plant waterer's names.

## Assembly

Test everything on the table first, with the pump in a bowl of water. Then close it up.

1. **Seal the probe's edges.** The board soaks up water through its cut edges. Brush two coats of clear varnish or epoxy on all edges below the electronics, tip included, and let it dry.
2. Solder three wires to the probe, about 120 mm long, or use its plug if it fits in the holder.
3. Slide the probe down through the slit in the holder, with its parts facing the wider side of the pocket. Its top should be 7 mm below the plate, which leaves 64 mm outside.
4. Tape the slit from below. Check once more that the probe works. Then fill the pocket with epoxy, in two or three thin pours, because a large amount at once gets hot. Keep epoxy out of the stake openings and the cable hole, and let it cure for a day.
5. Drop both stakes in from above. Put a ring of silicone on the plate, lead the probe's wires through the middle of the base, and bolt the holder on with four 10 mm countersunk screws from below.
6. Lead the pump's cable up through its own hole in the holder and the base. Put a cable tie round it inside, so that it cannot be pulled out, and seal the hole with silicone.
7. Finish all the soldering now, before the battery goes into the case: the boards with [D0 cut and checked](#wiring), the pump switch, the diodes, the heat switch, the panel's wires and the battery plug's socket. Lead the panel's wires down through the sunshade, the wire sleeve and the hood before you solder them. If you have to change the cell's own plug, cut and join one wire at a time, so that its two wires can never touch.
8. Tape the battery to the base with the heat switch touching it, and leave it unplugged. Screw the tray over them with the three **14 mm** screws. Shorter ones barely grip, and the boards could shift onto the battery.
9. Strap the radio boards to the tray. Fix the pump switch beside them with foam tape that does not conduct, and put soft foam between it and the hood's roof so that it cannot come loose. The tray's other two slots are blocked from below, so do not use a cable tie there. Check that no bare metal of one touches the other. Stick the antenna flat inside the hood's long wall.
10. Screw the sunshade to the hood with the 12 mm screws and nuts, bond in the panel, and seal its edge, the wire sleeve and the screws.
11. **Check the battery's plus and minus with a meter before you plug it in.** JST plugs are sold with either wire order, so do not trust the wire colors. The cell's plus must meet the wire to BAT+.
12. With the pump in a bowl of water, plug in the battery. **The pump must stay still.** If it runs, unplug the battery at once: the MOSFET is the wrong way round or broken.
13. Close the hood with four 10 mm screws.

**The container:** drill a 25 mm hole in its lid. Put the gland in, mark its two screw holes, drill them 3.4 mm, and fix it with the M3 screws and nuts. Lead the hose and the cable down through the gland. Push the hose onto the pump, and join the cable to the pump's wires **above** the water, under glue-lined heat shrink. Make a 2 mm hole in the side of the hose, about 1 cm below the gland and above the highest water. A little water squirts back into the container there: that is right.

**In the pot:** water the soil first, and open three slots with a knife. Hold the unit by its body, not by the solar panel, and press it in until the holder touches the soil. Press the soil against the probe, because an air gap reads as dry. Push the peg in 6 to 8 cm away from the probe. Tie the hose into its groove with two cable ties, ending about 2 cm above the soil. Hold the peg low down when you push. Leave the cable a low loop below the case, so that rain drips off it.

**Where to put it:** the pot needs a hole and a saucer. Choose a place where the whole container could run out without harm: not above sockets, electrical devices, a wooden floor or a neighbour's balcony.

## Setting it up

Automatic watering is **off** until you switch it on. First set up the [LoRa Receiver](https://github.com/boodskap/lora-receiver) and open its web page. The unit has its own card there, named "Watering".

**1. Calibrate the probe.** Every probe and every soil differs.

1. Let the soil dry until you would water the plant at the latest. Open the card's settings and press **Use the reading of now** beside **Probe voltage in dry soil**.
2. Water by hand until it drains, wait an hour, and wait for a new report. Press **Use the reading of now** beside **Probe voltage in wet soil**.

**2. Measure a dose.** Fill the container and put the end of the hose in a measuring jug, higher than the water in the container. Set **Switch on** to 1. After its next report, the unit gives one dose as a test, even if the soil is wet. This works only with a calibrated probe and a battery above 3.6 V. Compare the jug with the `water_given` reading, and set **Reading multiplied by** to 1000 × measured ÷ shown.

**3. Test that it stops.** Do this once for every unit you build. Set **Switch on** to 0, wait for a report, and set it to 1 again. While the pump runs, press the XIAO's reset button (hood off, everything dry). The pump must stop at once and stay off. If it does not, do not use the unit.

**4. Set the amounts,** put the hose back on its peg, and stay near for the first few doses.

| Setting | At first | Meaning |
|---|---|---|
| `switch_on` | 0 | 1 waters by itself, 0 only measures |
| `water_below_percent` | 30 | Waters below this moisture, until it is 5 points above. More than 80 counts as 80, and 0 never waters. Use less for a cactus |
| `water_seconds` | 10 | One dose. More than 30 counts as 30 |
| `period_s` | 1800 | Time between readings |
| `dry_mv`, `wet_mv` | 2500, 1300 | The calibration |
| `scale_per_mille` | 1000 | Corrects the millilitres |

A dose that would pass 60 seconds in 24 hours is not given at all. A big pot may need more than this unit can give.

It reports:

| Name | Meaning |
|---|---|
| `soil_moisture_percent` | 0 at your dry reading, 100 at your wet one. Left out when the probe fails |
| `watering` | yes if it has just given a dose |
| `water_given_ml` | in the last 24 hours, worked out from the pump's running time, not measured |
| `needs_water` | yes if the soil is dry and the unit is not going to water it: switched off, stopped, at the day's limit, or a weak battery |
| `water_low` | yes if two doses did not help and it has stopped |
| `sensor_fault` | yes if the probe's reading cannot be used |
| `voltage_mv` | the probe's voltage, for the calibration. The wetter, the lower |
| `temperature_c` | inside the housing |
| `battery_mv`, `charging`, `battery_low` | its battery |

**After `water_low`:** check the container, the pump, the hose and the probe, and refill. Then water the plant by hand. The unit starts again by itself once the soil is clearly wetter. You can also set **Switch on** to 0 and, after a report, to 1.

The receiver can pass the readings on to Boodskap, where each becomes a Signal. Its README says how.

### Settings over USB

Connect the unit by USB and open the Arduino IDE's Serial Monitor at any speed, with line ending "New Line". Type `help` for the commands and `show` for the settings, for example `set water_seconds 15`. Close the Serial Monitor and the unit starts again with them. Switching on over USB gives no test dose.

## Using a LoRaWAN gateway

You need a LoRaWAN gateway in range and a network server, such as The Things Stack or ChirpStack 4. The home receiver is not a LoRaWAN gateway. The firmware is set to India's IN865 band. For another country, change `LORAWAN_REGION` in `config.h`, and check that your antenna and the home receiver's frequency are allowed there.

1. Connect the unit by USB and type `show` to see its DevEUI. Register it on your network server as an OTAA device, Class A, LoRaWAN 1.0.4 with regional parameters RP002-1.0.4. Then type:
   ```
   joineui 0000000000000000
   appkey  <the 32 digits from the network server>
   link lorawan
   ```
2. Paste [`lorawan/payload_formatter.js`](lorawan/payload_formatter.js) into the network server, for uplinks and downlinks. It gives the same names as the table above.
3. Pass the readings on. Boodskap accepts The Things Stack's custom webhook and ChirpStack's HTTP integration, both as JSON. Follow the LoRaWAN steps in your Boodskap Space for the address and the authorization header.

A unit that has its keys can also be moved from the receiver's web page. If it cannot join in six tries, it comes back to the receiver by itself.

To change settings from the gateway, send a downlink on port 1. The unit takes it after its next reading.

| JSON, with the formatter | Bytes | What it does |
|---|---|---|
| `{"switch_on": 1}` | `00 30 02` | Waters by itself, and gives one test dose |
| `{"switch_on": 0}` | `00 30 00` | Only measures |
| `{"water_seconds": 15}` | `00 2D 1E` | The size of a dose |
| `{"water_below_percent": 35}` | `00 2E 46` | Waters below this moisture |
| `{"dry_mv": 2500, "wet_mv": 1300}` | `00 0C 88 27 0D A8 14` | The calibration |
| `{"link": "receiver"}` | `02` | Go back to the home receiver |

## Limits and cautions

- **Keep the container small.** Never connect this unit to a tap, a tank or a pump on the mains.
- **Not for plants that cannot wait, and not for long absences** until you have watched it for some weeks. When in doubt it does not water.
- **One reading point.** It knows the soil only beside the probe, in the top 6 cm or so. Fertiliser, temperature and loose soil all shift the reading.
- **Mosquitoes.** Keep the lid on and the gland tight, and change the water every week. Look for larvae when you refill.
- **Not drinking water.** Label the container, and keep it away from children and pets, above all with fertiliser in it. Rinse the pump after using fertiliser.
- **Check the air hole** in the hose when you refill. If it is blocked and the hose ends lower than the water, the container can run empty by itself.
- **A dry pump** wears out quickly. This one runs dry for two doses at most before the unit stops, but refill in time.
- **Battery.** Do not use a swollen, dented or unprotected cell. The heat switch acts only on solar charging, not on USB charging. With the hood off for USB, keep it dry.
- **Battery life is an estimate:** about 3 mAh a day for measuring and reporting to the home receiver, and up to 4 mAh a day for the pump, so about two months without sun. LoRaWAN over a long distance uses more. In dense shade or indoors, plan to charge by USB.
- **Pointed stakes and peg.** Keep loose ones away from small children.
- **Strength.** In a computer estimate for ASA at 60 °C, a stake held its half of a 20 N sideways knock at the top of the case with a factor of 3.0, and the peg a 10 N pull on the hose with a factor of 3.7. The goal was 2. That is for a typical print: a badly bonded stake could snap at about that knock. These are not physical tests, and in loose soil the unit would tip well before that.
- **Privacy.** Readings to the home receiver are signed, so they cannot be forged without your key, but they are not encrypted. LoRaWAN encrypts them.
- **Radio rules.** The home link uses 865.4 MHz, in India's licence-exempt 865 to 868 MHz band. Other countries have other rules.

## Packaging

![The open box from above, with the plant waterer and its parts in their thermocol pockets](docs/images/packaging_open.png)

A snug cardboard box, 250 x 225 x 100 mm inside, with pockets cut from flat thermocol (EPS) sheets. [`packaging`](packaging) has the cutting files, full-size paper patterns and a packing guide, with notes on sending the battery. It is a design: nothing has been cut or drop-tested yet.

## To make this a product

It is meant as a starting point that a company can take further. **It must not be sold or installed for others as it is.**

- **Test first:** the pump switch with real parts, hot and cold, with a program that hangs on purpose. The pump's real flow at 3.6 to 4.2 V. The probe's drift over a season, in several soils. Rain, sun and algae.
- **A pump switch that checks itself.** The circuit board has a second transistor in series, but nothing notices when one fails. Add that, and a current sensor that notices a dry, stuck or unplugged pump.
- **See the water:** a float switch or a level sensor in the container, and a flow sensor in the hose.
- **Two probes per pot,** so that one bad reading is noticed.
- **A better pump.** The cheap one has brushes and wears out. A small peristaltic pump measures the dose more exactly and does not siphon.
- **One board with its own certified radio module,** in place of the carrier board and the two bought radio boards.
- **Look into:** WPC equipment type approval for the radio, BIS registration for the cell (IS 16046 Part 2), UN 38.3 for shipping the cells, an IP rating (IS/IEC 60529) for the case, and the rules for electronic and battery waste. Rules change, so ask for the current list.

## In this repository

| Folder | What is in it |
|---|---|
| [`firmware/plant_waterer`](firmware/plant_waterer) | The program. `water_plan.h` holds the rules for watering, `soil_math.h` the probe's arithmetic, and `config.h` the limits. `sensor_node.h` and `sensor_link.h` are shared with other sensor products and come from the [receiver's repository](https://github.com/boodskap/lora-receiver) |
| [`lorawan`](lorawan) | Payload formatter for The Things Stack and ChirpStack |
| [`hardware`](hardware) | STL, 3MF and STEP files, the parametric source with its strength tests, and the [circuit board](hardware/pcb) |
| [`docs`](docs) | Wiring diagram and pictures |
| [`tests`](tests) | Checks that need no hardware: `tests/run.sh` |
| [`packaging`](packaging) | Cardboard box and thermocol insert: cutting files, paper patterns and the packing guide |

## License

[MIT](LICENSE). The program uses [RadioLib](https://github.com/jgromes/RadioLib), which has the MIT license too.
