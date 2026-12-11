# TLoRa-Dual-Meshtastic

**Meshtastic for the LilyGO T-LoRa Dual** — a variant and a small set
of driver patches that get Meshtastic running on a board it never
targeted.

The **LILYGO T-LoRa Dual (T-ELRS)** is an ExpressLRS drone RC board
(Gemini / True Diversity) with two LR1121 radios on one SPI bus.
Meshtastic builds one radio interface at startup, so this port runs
**one radio at a time** — chosen at boot, with LED feedback — on
define-guarded patches that leave every other board untouched. The
hardware findings below were bench-proven in the sibling MeshCore
port on 2026-11-28.

> **MeshCore version of this project:**
> https://github.com/chadodes/TLoRa-Dual-MeshCore

**Web flasher** (flash from the browser, no toolchain):
https://chadodes.github.io/TLoRa-Dual-Meshtastic/

**Current: Stage 2** — boot-time radio select + LED feedback. Either
radio can be active (Radio 1 = indoor antenna, Radio 2 = outdoor);
the other is parked in reset. Stage 2 was built and hardware-verified
2026-11-29 — see Progress.

## The board

![T-LoRa Dual — front and back](images/tlora-dual-front-back.jpg)

![T-LoRa Dual pinout](images/tlora-dual-pinout.jpg)

**Get the board:** [T-LoRa Dual at LilyGO](https://www.lilygo.cc/3cbm9h) — *affiliate link: buying through it supports this project at no extra cost to you.* Images: LilyGO.

**Board docs:** [LilyGO T-LoRa Dual wiki](https://wiki.lilygo.cc/products/t-lora-series/t-lora-dual/) — official pinout, specs, and schematic.

| | |
|---|---|
| Board | LILYGO T-LoRa Dual (T-ELRS), variant **915 MHz [H757-03]** (order LILYGO-95460) |
| MCU | **One** ESP32-PICO-D4 (rev v1.1), 4 MB embedded flash, Wi-Fi + BT 4.2/BLE |
| Radios | **Two** Semtech LR1121 (sub-GHz + 2.4 GHz), shared SPI bus |
| Front end | AT2401 switch/FEM, driven from ESP32 GPIOs |
| Interface | 4 pins only: GND, +5V, TX, RX — **no USB** |
| Antennas | 2× dual-band T-antennas stamped "2.4G / 915M", U.FL/I-PEX |

### Pin map (from LilyGO docs, bench-verified)

Shared SPI: SCK 25, MOSI 32, MISO 33

| Radio 1 | GPIO | Radio 2 | GPIO |
|---|---|---|---|
| CS | 27 | CS | 13 |
| DIO9 / IRQ | 37 | DIO9 / IRQ | 34 |
| RST | 26 | RST | 21 |
| BUSY | 36 | BUSY | 39 |

AT2401 control: TX1 = GPIO 14, RX1 = GPIO 10, TX2 = GPIO 15, RX2 =
GPIO 9. Status LED = a WS2812 NeoPixel on GPIO 5 (Meshtastic
`HAS_NEOPIXEL`). BOOT button on GPIO 0. The variant is registered as
`PRIVATE_HW` (255).

## Why a naive port fails

1. **LDO-wired radio.** The board has no DCDC inductor for the
   LR1121. Meshtastic's LR11x0 driver selects the DC-DC regulator
   unconditionally; in that mode the radio core supply goes unstable
   under PA load — RX works, TX never completes, and the chip loses
   its packet type. The patch adds `LR11X0_USE_LDO_REGULATOR`: when
   defined, the driver calls `setRegulatorLDO()` instead (init and
   chip-recovery paths).

2. **High-power PA only.** The sub-GHz antenna path is wired to the
   LR1121's HP PA output; the LP output is unrouted (measured:
   22 dBm HP → RSSI −43 across the bench; 10 dBm LP → −111, leakage
   only). Meshtastic already has the fix: the variant sets
   `LR11X0_FORCE_HP_PA`.

3. **AT2401 front-end on MCU GPIOs.** Meshtastic's LR1121 RF-switch
   support covers tables driven by the radio's DIO pins; this
   board's FEM hangs off ESP32 GPIOs (TX1 14, RX1 10). The patch
   drives them at the points that bracket TX/RX
   (`configHardwareForSend`, `startReceive`, and the post-TX re-arm
   path), under `LR11X0_FEM_TX_PIN` / `LR11X0_FEM_RX_PIN`. Radio 2's
   FEM TX line is GPIO 15; its RX line is GPIO 9 — an ESP32-PICO-D4
   flash pin — and is never driven (the MeshCore bench work proved
   Radio 2 passes traffic both ways with that line floating).

Other variant facts: TCXO 1.6 V on DIO3, shared SPI (SCK 25,
MOSI 32, MISO 33), Radio 1 CS 27 / DIO9 37 / RST 26 / BUSY 36,
status LED is a WS2812 NeoPixel on GPIO 5, BOOT button on GPIO 0.

## Layout

- `variants/esp32/tlora-dual/` — the Meshtastic variant. Copy into a
  meshtastic/firmware checkout at the same path.
- `patches/` — small, define-guarded patches to three upstream files
  (`LR11x0Interface.cpp`, `RadioInterface.cpp`,
  `RadioLibInterface.cpp`). Apply with `git apply`. No other board
  is affected: every hunk is inert unless the variant's defines are
  set.

Built against meshtastic/firmware `develop` @ `4b66e50`
(2026-11-29), Meshtastic 2.8.3.

## Build

```
git clone https://github.com/meshtastic/firmware
cd firmware
cp -r /path/to/this/repo/variants/esp32/tlora-dual variants/esp32/
git apply /path/to/this/repo/patches/*.patch
pio run -e tlora-dual
```

## Stage 2: radio select + LED feedback

Stage 2 selects the radio at boot. The choice lives in NVS
(`tlora`/`radio`, default Radio 1) and the unselected radio is
parked in reset, exactly as Radio 2 was in Stage 1.

- **Switch radios:** hold the BOOT button for ~2 seconds. The LED
  blinks the new radio's colour three times and the node reboots
  onto it.
- **Boot indication:** three blinks at power-up — **white =
  Radio 1** (indoor antenna), **amber = Radio 2** (outdoor antenna).
- **Activity:** red flash on transmit, green flash on receive.

Under the hood the variant exports the selected radio's pin set as
globals; `RadioInterface.cpp` passes them to the LR1121 constructor
in place of the compile-time macros, the FEM helpers use the
matching front-end pins (Radio 2's RX line is the 0xFF "not wired"
sentinel), and `RadioLibInterface` calls the variant's LED hook when
a packet lands.

Live mid-session swapping remains out of scope — Meshtastic builds
one radio interface at startup.

## Flashing

The board has no USB: flash over its 4-pin UART with a USB-serial
adapter (bench setup: an ESP32-C6 dev board's **CH343**, port COM4,
baud **460800**), holding **BOOT while powering the board up** to
enter download mode — or use the **web flasher** linked at the top.

Switching firmware families (MeshCore ↔ Meshtastic) needs a **full
erase first** — partition layouts and settings storage differ. Flash
the merged factory image at 0x0 with esptool, antennas attached.
First test peer is the Meshtastic phone app (this node speaks
Meshtastic, not MeshCore).

Upgrading within Meshtastic (Stage 1 → Stage 2) needs **no erase**:
a plain `write_flash 0x0` of the factory image keeps the node's
identity and settings, and the radio selection defaults to Radio 1
on first boot.

## Progress

- **2026-11-29** — Variant and driver patches authored against
  meshtastic/firmware `develop`; first build green; this repo
  published with the variant, the patch file, and these notes.
  Stage 1: factory image 2,119,696 B, SHA256 `8b0ed37f…e42393b`.
- **2026-11-29 — Stage 1 hardware verified.** Flashed after a full
  erase; clean LR1121 init (TCXO 1.6 V, TX 22 dBm HP PA). The node's
  first nodeinfo transmission **completed** (705 ms) — the exact
  operation the stock driver can never finish on this board, so the
  LDO patch is proven on real hardware. Two-way traffic with an
  existing node (SolRak) on LongFast (906.875 MHz): our broadcast was
  rebroadcast back to us and ACKed (SNR 11.25, RSSI −65), and the
  other node's nodeinfo was received cleanly (SNR 7.5). Region US,
  node name "TLora-Dual". The two brownout resets in the test logs
  are a power-down artifact — they happen when the bench PSU is
  unplugged and the board runs briefly on its capacitors — not an
  in-operation fault.
- **2026-11-29 — Stage 2 built and hardware verified.** Boot-time
  radio select + LED feedback, mirroring how the MeshCore port
  switches transports. No-erase upgrade from Stage 1 preserved node
  identity, Wi-Fi settings, and the node DB. Boot 1 on Radio 1:
  clean LR1121 init, nodeinfo TX completed and rebroadcast heard. A
  2 s BOOT hold wrote the new selection to NVS and rebooted the
  board; boot 2 came up on Radio 2 and a public-channel message
  TX-completed (1009 ms) and was rebroadcast by two other nodes
  (implicit ACK), followed by more clean TX/RX including a PKI DM
  with a real ACK. LED language confirmed on the bench: white ×3 =
  Radio 1 boot, amber ×3 = Radio 2, red flash on TX, green flash on
  RX. No radio errors (-20/-707) in either boot. Stage 2 factory
  image `tlora-dual-meshtastic-2.8.3-stage2.factory.bin`,
  2,120,208 B, SHA256
  `768e8441a15e81ccbb571e19b5f5b08dcd6357a30e814edac9a65a5db927b73f`.

## Credits

- [Meshtastic](https://github.com/meshtastic/firmware) — the
  firmware this variant plugs into (see upstream for its license).
- [RadioLib](https://github.com/jgromes/RadioLib) by Jan Gromeš —
  the LR1121 driver underneath Meshtastic's radio interfaces.
- LilyGO for the hardware and published pin documentation.

## Support this project

This is a spare-time hobby project: one board, one bench, and a lot
of serial logs. If the firmware or the notes here saved you time —
or you just enjoy seeing oddball hardware get proper mesh support —
you can sponsor the work:

**[Sponsor @chadodes on GitHub Sponsors](https://github.com/sponsors/chadodes)**

Entirely optional, no strings attached — everything here stays free
either way. Bench reports from your own board are worth just as much.

