# BlueSCSI v2 target-mode reselection: pin analysis

Source tree: `C:\bs\src` (base 5e64e3b), clone of https://github.com/BlueSCSI/BlueSCSI-v2.
Schematic: `hardware/Desktop_50_Pin/Desktop_50_Pin_TopConn.kicad_sch` and `LED_Indicators.kicad_sch`
(https://github.com/BlueSCSI/BlueSCSI-v2/tree/main/hardware/Desktop_50_Pin). Nets below come from a
script that parsed the KiCad wires, labels and pin positions (not read by eye); the GPIO labels match the
firmware pin map, which is the cross-check.

## Verdict

A spec-compliant reselection is NOT feasible on this board: the I/O driver is hardware-gated by our own
BSY output, so releasing BSY also releases I/O. A non-standard variant that holds BSY throughout
works electrically but only for an initiator that cooperates (our T130X driver could).

## 1. What the shared GPIOs connect to

All bus buffers are 74LVT125 quad buffers (U13-U16), data buffers are 74LVT245 (U4-U9). The 125s have
active-low OE. Each output section ties A and OE to the same GPIO net (or A to the GPIO and OE to
oBSY), so it is a pseudo open-collector: GPIO low enables the buffer and pulls the line low; GPIO
high makes it Hi-Z; a 4.7k pull-up (R22 on oSEL, R23 on oBSY) holds the net. Receivers return through
1k resistors into the shared GPIO. Direction of the bus buffers is NOT set by a GPIO except the data
transceivers (DATA_DIR, GPIO 9, net DBPTr -> DIR of U4/U9). Everything else is the GPIO's own
direction plus the OE gating below.

| GPIO | Net | Output path | Input path |
|---|---|---|---|
| 22 | oIO | U13-1A -> I/O bus line (U13-1Y), U13-1 OE = oBSY (GPIO 27) | U13-4 (4A=I/O bus, 4Y=iIO) -> R65 1k -> GPIO 22; U13-4 OE = !oBSY |
| 21 | oSEL | U14-3 (A and OE both = oSEL) -> SEL bus line | U15-2 RST receiver (A and OE = RST bus, Y=iRST) -> R66 1k -> GPIO 21 |
| 18 | oCD_iSEL | U14-1A -> C/D bus line, U14-1 OE = oBSY | U14-2 (SEL receiver, Y=iSEL) -> R11 -> J10 pin 3 -> J10 pin 2 -> GPIO 18 |
| 20 | oMSG_iBSY | U15-1A -> MSG bus line, U15-1 OE = oBSY | U16-3 (BSY receiver, Y=iBSY) -> R29 1k -> GPIO 20 |
| 27 | oBSY | U16-2 (A and OE = oBSY) -> BSY bus line; also gates U13-1, U14-1, U15-1, U13-2 (REQ) OE | none |

- `!oBSY` is produced by a 74HC14 inverter on the LED sheet (`LED_Indicators.kicad_sch`, U8). It enables
  the I/O, C/D, MSG and REQ receivers only while we are NOT driving BSY (`Desktop_50_Pin_TopConn.kicad_sch`
  lines 4450, 5466, 5594, 5616, 6268).
- GPIO 18 is selected by a 3-pin header J10 (pin 1 = R28/iCD, pin 3 = R11/iSEL). The sheet labels
  the left side "Target Mode" and right side "Initiator Mode" (lines 3898, 3920). Target firmware
  reads SEL on 18, so J10 must be on iSEL.
- There is NO RST driver on this board. U15-2 only receives RST; SW1 shorts it. `SCSI_OUT_RST` (22) in
  `BlueSCSI_platform_gpio_v2.h:48` therefore drives the I/O line (gated by BSY), not RST.

## 2. SEL and I/O at the same time; does 22 touch RST; does driving 21 hurt RST receive

- SEL and I/O are separate GPIOs (21 and 22) and separate buffers (U14-3, U13-1): yes, simultaneously.
  Condition: the I/O buffer only drives while GPIO 27 (our BSY) is low.
- GPIO 22 as output drives only I/O (see section 1). It does not touch RST on this board.
- GPIO 21 driven low asserts SEL. The RST receiver reaches the same pin through 1k, so with 21 as an
  output the RST input is masked. Firmware already accounts for it: `scsiPhy.cpp:171` ignores the RST
  IRQ when the OE bit for `SCSI_OUT_SEL` is set. Set OE only after the output latch is high
  (target init does this: `BlueSCSI_platform.cpp:1116`, `SCSI_RELEASE_OUTPUTS` sets the latch high).

## 3. Reading BSY while driving SEL and I/O

BSY is read on GPIO 20 (`SCSI_IN_BSY`, `BlueSCSI_platform_gpio_v2.h:62`). Works if GPIO 20 stays an input
(do not call `SCSI_ENABLE_CONTROL_OUT`, which sets OE on 18 and 20, `gpio_v2.h:144`). But while GPIO 27
holds BSY low we cannot see the initiator's BSY: the bus line is wire-ORed and our own pull-down
masks it.

## The blocking problem

SCSI-2 reselection requires I/O true while BSY is released (target releases BSY, initiator sees
SEL + I/O + its ID + !BSY, then asserts BSY). Here releasing BSY (GPIO 27 high) disables the I/O
driver (U13-1 OE = oBSY) at the same moment, so I/O falls with BSY. No GPIO pattern gives
"I/O asserted, BSY released". A 5380-class initiator such as the Trantor T130B needs !BSY with I/O
true, so its hardware reselect detect cannot fire.

## Pin sequence for the non-standard variant (untested)

For an initiator that polls SEL + I/O + its ID on the data bus without requiring BSY false:

1. Bus free: GPIO 18 (SEL) and GPIO 20 (BSY) both read inactive for a settle delay.
2. `SCSI_OUT(BSY,1)` (GPIO 27 low); `SCSI_OUT_DATA(1<<target_id)` (sets DATA_DIR 9 high, OE on 0-8).
   Wait 2.4 us. Read `SCSI_IN_DATA()`; if SEL active or a higher ID bit is set: release and retry.
3. GPIO 21: latch high, `gpio_oe_set` (SEL asserted by `SCSI_OUT(SEL,1)`). RST IRQ is masked by the OE check.
4. `SCSI_OUT(IO,1)` (GPIO 22 low; buffer enabled because BSY is low).
5. `SCSI_OUT_DATA((1<<target_id)|(1<<initiator_id))`, deskew delays.
6. Do not release BSY. Wait for the initiator, unobservable on the bus, so use a fixed timeout or a
   cooperating initiator.
7. Release SEL (`SCSI_OUT(SEL,0)`, then OE clear), release data (`SCSI_RELEASE_DATA_REQ`), enter MESSAGE_IN
   with I/O still asserted and BSY still held.

Do not copy from `scsiHostPhySelect` (`scsiHostPhy.cpp:77`): `SCSI_ENABLE_INITIATOR` (`gpio_v2.h:125`) makes
GPIO 22 an input and 18 an input and sets OE on 21 and 26; `SCSI_RELEASE_OUTPUTS` at its failure paths
(`gpio_v2.h:166`) sets every latch high, including I/O. The initiator code also never drives its own
ID during arbitration (it only checks the bus is empty for 10 us), so it is no model for target arbitration.
`scsiHostPhyReset` (`scsiHostPhy.cpp:55`) toggles GPIO 22 and on this board would only pulse I/O.

## 5. Upstream history

- The disabled `scsiDisconnect` / `scsiReconnect` (`lib/SCSI2SD/src/firmware/scsi.c:1517`, `1535`) were
  already commented out in the first commit that contains them, the SCSI2SD-V6 import
  (`404a106f`, found with `git log -S`). It is inherited, not a BlueSCSI decision. That code used a
  SCSI2SD FPGA/CPLD path with independent BSY/I/O control, which this board does not have.
- Searched BlueSCSI/BlueSCSI-v2 issues and PRs (`gh search`) for reselect, reselection, disconnect,
  reconnect, arbitration: no issue or PR proposes or explains reselection support.
- https://github.com/BlueSCSI/BlueSCSI-v2/issues/405 (open): "main-loop work runs inside a SCSI phase" - the
  DaynaPORT host hang caused by the firmware holding the bus. It is the practical cost of having no
  disconnect, but the thread does not mention reselection.
- https://github.com/BlueSCSI/BlueSCSI-v2/issues/360 notes the Disconnect-reconnect mode page makes a
  NEC controller fail; unrelated to the bus logic.

## Not established

- Whether the 2023.09a board you hold matches `Desktop_50_Pin`; the Centronics, DB25 and PowerBook
  schematics were not compared, and the pre-09a SEL on GPIO 19 was not examined.
- OE wiring of U16-3 (BSY receiver) and U14-2 (SEL receiver) came out unconnected in the parse; assumed
  grounded since the firmware reads those signals reliably.
- No bench test, no scope. No Discord or wiki discussion was searched (no access).
- Whether a 5380-based initiator could ever accept a BSY-held reselection with a stock driver.
