# RC car controller on HESTORE HS-005

Open **rc-car.kicad_pro** in KiCad 9 or newer. The PCB and schematic have been loaded and exported with KiCad 10.0.6. Project-local symbol and footprint libraries are included. This is an assembly plan for an existing solderable breadboard, not a replacement PCB fabrication design.

The Arduino serial test firmware is in **firmware/rc_car_serial/rc_car_serial.ino**. See **firmware/README.md** for Hungarian upload, USB test-power and command instructions. Its GPIO25/26/27/14 mapping matches J2 on this board. No motors start automatically at boot.

## Firmware and checks

The gamepad firmware is in [rc_car_shield](firmware/rc_car_shield).
See the [Shield guide](firmware/SHIELD-README.md) for the board and controls.
The web interface is disabled without local configuration. Copy the example
to `WebConfig.local.h` locally. Keep credentials and compiled firmware private.

Run `sh test.sh` with a C++17 compiler, Node.js and Python 3. It uses hardware
stubs and generates the design in a temporary directory. No board is needed.
The editable project and source files are tracked. Generate SVG and validation
output with `python3 generate.py` in a scratch copy. Export PDFs, netlists and
rule reports with KiCad as needed.

## Source and generated files

- `rc-car.kicad_pcb`, `rc-car.kicad_sch`, `rc-car.kicad_pro`: editable project.
- `rc-car-top.svg`, `rc-car-top.pdf`: self-contained A3 complete electrical architecture and board assembly view, including all seven external blocks, capacitor values, connector pinouts and jumper endpoints.
- `rc-car-architecture.svg`, `.pdf`: explicit aliases of the full architecture drawing.
- `rc-car-board.svg`, `.pdf`: additional enlarged board-only assembly view.
- `kicad-export/rc-car-native-top.svg` and `.pdf`: direct KiCad layer exports.
- `rc-car-schematic.pdf`: expanded schematic exported by KiCad, including the external architecture.
- `rc-car.net`: PCB netlist; external blocks are marked off-board and remain in the schematic.
- `bom.csv`: component values and hole locations, in pin order.
- `external-bom.csv`: battery, fuse, switch, buck, driver and motors with their external terminal connections.
- `wiring.csv`: every jumper, its net, solder endpoints and estimated wire length including bends.
- `generate.py` and `architecture.py`: regenerate the design, local libraries and assembly SVGs; check strip/jumper connectivity and the external wires drawn on the architecture sheet.
- `validation.txt`, `erc.txt`, `drc.txt`: checks and native KiCad reports.

## Mechanical arrangement

The stock board envelope is 83 × 54 mm. Column 1 is left; row J is above row A, matching the HS-005 product photograph. Numbered holes use 2.54 mm pitch. Each column's F–J strip and A–E strip is independently connected on B.Cu. All four rail rows are modeled as continuous 30-hole strips, with top/bottom GND and 5 V explicitly joined by wires. Verify continuity on the actual board before assembly; bridge any factory rail breaks if present.

The grid origin and component body outlines are nominal, derived from the supplied dimensions and the product photograph, rather than a manufacturer mechanical drawing. Check the board and actual DevKit against a 1:1 native export before modifying hardware.

Fit two **1×15 female socket strips** at **J15–J29** and **B15–B29**, 25.4 mm apart. Align them using the unplugged DevKit while soldering. The module is removable, with USB facing left and antenna facing right. Header holes are x=40.23…75.79 mm; rows are y=12.70 and 38.10 mm. The assumed DevKit body is approximately 52 × 28.3 mm.

The selected board is specifically **HESTORE ESP-WROOM-32-ESP32S, article 100.446.79**. HESTORE lists the actual body as **49.8 × 28 mm**, a 25.4 mm header-row spacing and 5 V power through VIN. The dashed 52 × 28.3 mm drawing outline remains a nominal assembly envelope; verify the header-to-body and antenna offsets on the actual module before cutting.

**Pinout correction:** earlier exports reversed the lower header row. With USB left and antenna right, the corrected lower row from B15 to B29 is **3V3, GND, D15, D2, D4, RX2, TX2, D5, D18, D19, D21, RX0, TX0, D22, D23**. This is checked against page 2 of HESTORE's linked pinout PDF, and all 30 pin names now appear in the board view. `esp32-pinout-reference.json` records that source transcription; `socket-pinout.csv` lists the socket holes and nets.

If assembling from an earlier export, correct these connections before power:

- C5 and C6 are now **removed**, together with their dedicated jumpers W16/W17. Do not fit a 100 nF capacitor on the 3V3 side of the perfboard.
- W14 moves from A28–B11 to **A16–B11** (GND).
- W15 moves from A29–B12 to **A15–B12** (3V3).
- W18 moves from A28–BN28 to **A16–BN16** (GND).
- **A28/B28 are D22, and A29/B29 are D23.** Leave both strips free of these capacitors and jumpers. The earlier W18 would incorrectly ground D22.

The board retains all 420 stock holes. There is no USB cutout: USB is used only for programming, and the ESP32 can be removed from its female sockets for that purpose. Installed operation uses the external buck's regulated 5 V through the DevKit VIN pin.

- Antenna clearance: from the right edge back to x=79.8 mm, y=10…41.5 mm. No stock holes are removed here. The electrical keepout starts at x=79.5 mm and extends beyond the board; no copper or jumper enters it. The nominal antenna extends past the original right edge to approximately x=86.5 mm.

Confirm the antenna start before cutting the remaining antenna notch; common DevKit V1 clones vary. Keep the antenna overhang clear of chassis metal, battery and external cabling. The existing mounting holes are not dimensioned in this model; use the actual board's holes and nonconductive supports.

## Connections

| Connector | Pin | Connection |
|---|---:|---|
| J1 | 1 at TN2 | GND from external buck |
| J1 | 2 at TP2 | Regulated +5 V from external buck |
| J2 | 1 at A5 | D0, GPIO25 |
| J2 | 2 at A6 | D1, GPIO26 |
| J2 | 3 at A7 | D2, GPIO27 |
| J2 | 4 at A8 | D3, GPIO14 |
| J2 | 5 at A9 | GND to external MOTH-5A |

**Visible VIN power path:** J1 pin 2 at TP2 → upper +5V rail → TP15 → W05 → I15 → connected J15 socket pin → ESP32 VIN. J1 pin 1 at TN2 connects to the GND rail, and W06 connects that rail to the socket's GND pin. Both top views label `5V IN → ESP32 VIN` and identify W05 at the VIN pin. Supply regulated **5 V**, not the motor battery voltage, to J1.

J1 is a 1×2, 2.54 mm header along the two upper rails. J2 is a 1×5, 2.54 mm header. Map the cable by the MOTH-5A's printed signal names; this header order is the controller's order, not a claim about the driver's physical connector order. D0/D1 control one motor and D2/D3 the other.

Physical off-board connector identities are explicit in the drawing:

| Connector | Role | Pin 1 | Pin 2 / remaining pins |
|---|---|---|---|
| J1 | 5V logic input from buck | GND | 2: +5V → ESP32 VIN |
| J2 | MOTH control header | D0 | 2: D1; 3: D2; 4: D3; 5: GND |
| P1 | Switched 7.2V and GND to MOTH | +7.2V → Vcc | 2: load GND → GND |
| P2 | Switched 7.2V and GND to buck input | +7.2V → VIN+ | 2: load GND → VIN− |
| M1 | Drive motor pair | A1 | 2: A2 |
| M2 | Steering motor pair | B1 | 2: B2 |

P1, P2, M1 and M2 are external two-pole harness connections, not connectors installed on the HS-005. Use connectors and wiring rated for the motor currents.

**Naming from the actual sources:** HESTORE specifies the MOTH-5A control pins as D0/D1 for Motor 1 and D2/D3 for Motor 2; the product photograph also shows GND, 3V3 and 5V. The accompanying TA6586 datasheet names the IC supply **Vcc**, ground **GND** and outputs **FO/BO**. A1/A2 and B1/B2 are this project's motor-harness aliases for the two FO/BO pairs, not claimed supplier screw-terminal markings. The schematic assigns FO/BO names to the harness aliases as a logical convention. The published product material does not establish the physical left-to-right screw-terminal order; identify the Motor 1 and Motor 2 pairs on the actual module, and verify the desired direction when testing.

**Required:** D0–D3 each need a **10 kΩ pulldown to load GND**, implemented by R1–R4. Motor outputs **A1/A2 and B1/B2 are floating H-bridge pairs, not ground-referenced returns**. **Do not connect either motor terminal to common GND.**

Motor power goes directly to the external MOTH-5A. Its ground, buck ground and controller ground must be common. The board's 5 V rails power the DevKit VIN/5V pin and decoupling; they do not carry motor current. Remove buck power before connecting USB unless the specific DevKit's power-source isolation has been checked.

## Complete external architecture

BT1 is a 7.2 V NiMH battery. SW1 is the **PSM20V11A electronic latching power module**, wired using all four power terminals:

| PSM20V11A terminal | Wire connection |
|---|---|
| IN+ | Battery positive through F1, near the battery connector |
| IN− | Battery negative |
| OUT+ | MOTH-5A Vcc and buck VIN+ |
| OUT− | Common load GND: MOTH GND, buck VIN−/VOUT−, HS-005 and ESP32 GND |

The module's pushbutton toggles the load on/off. Its supplier lists 3.3–20 V input and 11 A maximum operating current; the combined drive/steering motor load and logic supply must fit its actual operating limits. Select F1 and wire ratings for the actual motors' stall currents; the fuse rating remains unspecified because the motor ratings were not supplied. Do not infer an 11 A fuse value from the module's maximum rating.

U2 is a **non-isolated buck converter: 7.2 V input, regulated 5.0 V output / 2 A**. VIN− and VOUT− share common GND. VOUT+ supplies J1 pin 2 and, through the stock rail and W05, ESP32 VIN. The ESP32's onboard regulator supplies the 3V3 net; the buck does not feed 3V3 directly.

One common **load GND**, supplied by **SW1 OUT−**, joins buck VIN−/VOUT−, J1 pin 1, both HS-005 ground rails, ESP32 ground and MOTH-5A GND. Battery negative is wired to **SW1 IN−**; do not add an external battery-negative-to-load-GND bypass around the module. This four-terminal wiring does not assume which conductor its internal electronics switch. With the module ON, the supply and return paths power the loads. The driver's heavy return wire goes straight to the external load-ground harness and then SW1 OUT−. J2 pin 5 carries the logic ground reference to that same load ground. Heavy motor current does not pass through J1, J2 or the perfboard.

U3 uses its motor supply to power the TA6586 driver circuitry. No separate regulated 5 V logic feed is connected; auxiliary module 3V3/5V header pins are left unused. D0/D1 drive channel A and M1 DRIVE MOTOR; D2/D3 drive channel B and M2 STEERING MOTOR. Both terminals of each motor connect to its H-bridge outputs. Neither black motor lead is common GND, because output polarity reverses.

Thick red/black lines on the architecture sheet show battery, driver power and motor-current wiring. Thin colored lines show 3.3 V control signals; thin red shows the regulated 5 V supply. Junction dots indicate connections. Crossings without dots are separate insulated wires. External blocks and their connector positions are functional diagrams; connect by printed terminal names, not the drawing's assumed physical terminal order. Keep the motor-current harness to the left/below the board, away from the outward-facing antenna.

Capacitors:

- C1: 1000 µF / 16 V, 5V–GND, 5.08 mm lead pitch, ≤10 mm body diameter; J4 positive, J6 negative.
- C2: 470 µF / 16 V, 5V–GND, 5.08 mm lead pitch, ≤8 mm body diameter; J10 positive, J12 negative.
- C3: 10 µF / 25 V, 3V3–GND, 2.54 mm formed lead pitch, ≤5 mm body diameter; C12 positive, C11 negative, on the DevKit's regulated 3.3 V output.
- C4: the **only added 100 nF ceramic**, across **H15 (5V/VIN) and H16 (GND)**, beside the socket's VIN/GND pins. Use a low-profile part that fits below the removable ESP32 module. The DevKit's existing onboard decoupling is retained.
- No added 100 nF capacitors are fitted on 3V3. C5/C6 and their dedicated wires W16/W17 are omitted. C3 remains the specified 10 µF capacitor on 3V3; C1/C2 remain the 5 V bulk capacitors.
- R1–R4: 10 kΩ pulldowns, small axial bodies ≤3.6 mm long. Form leads from row C, columns 5–8 to BN5–BN8 (12.7 mm span); position each body at y≈44.8 mm so it clears J2.

Use insulated jumper wire and solder only at the specified endpoints. Crossings are insulated, not junctions. Keep all wires below the removable module or outside its body. Fit the rail and socket-area wiring before installing the female headers where access is restricted. Capacitor dimensions and header height must allow the DevKit to seat fully.

## KiCad representation and checks

B.Cu represents the existing connected strips and rails. Dwgs.User represents real insulated jumpers with bends. F.Fab contains assembly outlines and labels; these are not new silkscreen printed onto the purchased board. Stock holes are modeled once with their drills; component and wire pins overlay their top annuli so the schematic retains individual pin identities without introducing duplicate drill operations.

The independent graph check joins only actual stock copper and listed jumper endpoints. It verifies that all used pins on a net connect, that no strip or wire joins different nets, and that jumper paths avoid the antenna keepout. It is not a substitute for checking the assembled hardware.

ERC leaves 22 isolated-label warnings for unused ESP32 pins that terminate at accessible breadboard strips. KiCad cannot treat Dwgs.User wires as copper connections: DRC therefore reports 16 unconnected items, corresponding to the 16 installed insulated wires. The final PCB DRC reports zero rule violations and zero footprint errors in addition to those 16 expected unconnected items. Do not route those ratsnest lines as new copper on the purchased board.

Before applying power, check 5V–GND and 3V3–GND for shorts, verify capacitor polarity, and confirm all four driver controls sit low with the ESP32 unpowered. Firmware should initialize all four outputs low and stop both motors when the radio link is lost.

## References

- [HESTORE HS-005 specifications and photograph](https://www.hestore.hu/prod_10043091.html)
- [Exact ESP32 board: HESTORE ESP-WROOM-32-ESP32S / 100.446.79](https://www.hestore.hu/prod_10044679.html)
- [HESTORE's linked ESP32 DevKit V1 pinout, page 2](https://www.hestore.hu/prod_getfile.php?id=15553)
- [HESTORE PSM20V11A module specifications](https://www.hestore.eu/en/prod_10052048.html)
- [PSM20V11A supplier terminal-label photograph](https://www.hestore.hu/images/comp/full/VjJiazBNX2NhQVAxMVM.jpg)
- [HESTORE MOTH-5A logic levels and D0–D3 assignments](https://www.hestore.eu/en/prod_10042252.html)
- [TA6586 manufacturer datasheet: shared motor/driver Vcc](https://www.hestore.eu/en/prod_getfile.php?id=13254)
- [Espressif ESP32 PCB layout and antenna guidance](https://docs.espressif.com/projects/esp-hardware-design-guidelines/en/latest/esp32/pcb-layout-design.html)
