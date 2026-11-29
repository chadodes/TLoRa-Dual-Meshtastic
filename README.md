# tlora-dual-meshtastic

Meshtastic firmware for the **LilyGO T-LoRa Dual (T-ELRS)** — the ESP32-PICO-D4
board with two LR1121 radios on one SPI bus. Sibling project to
[lilygo-dual-mesh](https://github.com/chadodes/lilygo-dual-mesh) (the MeshCore
port of the same board); the hardware findings below were bench-proven there
on 2026-11-28.

> **MeshCore version of this project:**
> https://github.com/chadodes/lilygo-dual-mesh

**Stage 1 (current): single radio.** Radio 1 only; Radio 2 is parked in reset.
Stage 2 (planned): boot-time radio select for indoor/outdoor antennas.

**First build succeeded 2026-11-29** — Meshtastic 2.8.3 (develop @ 4b66e50),
factory image `tlora-dual-meshtastic-2.8.3.factory.bin`, 2,119,696 B,
SHA256 `8b0ed37f78e70cc3008dc171be136b79a099f4e6506701254e35adae7e42393b`
(flash 84.7% of the app partition). **Hardware verified 2026-11-29** —
see Progress.

## Progress

- **2026-11-29** — Variant and driver patches authored against
  meshtastic/firmware `develop`; first build green (above); this repo
  published with the variant, the patch file, and these notes.
- **2026-11-29 — hardware verified.** Flashed after a full erase; clean
  LR1121 init (TCXO 1.6 V, TX 22 dBm HP PA). The node's first nodeinfo
  transmission **completed** (705 ms) — the exact operation the stock
  driver can never finish on this board, so the LDO patch is proven on
  real hardware. Two-way traffic with an existing node (SolRak) on
  LongFast (906.875 MHz): our broadcast was rebroadcast back to us and
  ACKed (SNR 11.25, RSSI −65), and the other node's nodeinfo was
  received cleanly (SNR 7.5). Region US, node name "TLora-Dual".
  The two brownout resets in the test logs are a power-down artifact —
  they happen when the bench PSU is unplugged and the board runs
  briefly on its capacitors — not an in-operation fault.
- **Stage 2 (in progress):** LED feedback baked into the variant, and
  boot-time radio select — Radio 1 (indoor antenna) / Radio 2 (outdoor
  antenna), toggled by a BOOT-button hold and persisted in NVS,
  mirroring how the MeshCore port switches transports. Live
  mid-session swapping is out of scope: Meshtastic creates one radio
  interface at startup from compile-time pins.

## Layout

- `variants/esp32/tlora-dual/` — the Meshtastic variant. Copy into a
  meshtastic/firmware checkout at the same path.
- `patches/lr11x0interface-tlora-dual.patch` — two small, define-guarded
  patches to `src/mesh/LR11x0Interface.cpp`. Apply with `git apply`.
  No other board is affected: both are inert unless the variant's defines
  are set.

Built against meshtastic/firmware `develop` @ `4b66e50` (2026-11-29).

## Board facts that make a naive port fail

1. **LDO-wired radio.** The board has no DCDC inductor for the LR1121.
   Meshtastic's LR11x0 driver selects the DC-DC regulator unconditionally;
   in that mode the radio core supply goes unstable under PA load — RX
   works, TX never completes, and the chip loses its packet type. The
   patch adds `LR11X0_USE_LDO_REGULATOR`: when defined, the driver calls
   `setRegulatorLDO()` instead (init and chip-recovery paths).
2. **High-power PA only.** The sub-GHz antenna path is wired to the
   LR1121's HP PA output; the LP output is unrouted (measured: 22 dBm HP
   → RSSI −43 across the bench; 10 dBm LP → −111, leakage only).
   Meshtastic already has the fix: the variant sets `LR11X0_FORCE_HP_PA`.
3. **AT2401 front-end on MCU GPIOs.** Meshtastic's LR1121 RF-switch
   support covers tables driven by the radio's DIO pins; this board's
   FEM hangs off ESP32 GPIOs (TX1 14, RX1 10). The patch drives them at
   the points that bracket TX/RX (`configHardwareForSend`,
   `startReceive`, and the post-TX re-arm path), under
   `LR11X0_FEM_TX_PIN` / `LR11X0_FEM_RX_PIN`. Radio 2's RX line is
   GPIO 9 — an ESP32-PICO-D4 flash pin — and is never driven.

Other variant facts: TCXO 1.6 V on DIO3, shared SPI (SCK 25, MOSI 32,
MISO 33), Radio 1 CS 27 / DIO9 37 / RST 26 / BUSY 36, status LED is a
WS2812 NeoPixel on GPIO 5 (Meshtastic `HAS_NEOPIXEL`), BOOT button on
GPIO 0, registered as `PRIVATE_HW` (255).

## Build

```sh
git clone https://github.com/meshtastic/firmware
cd firmware
cp -r /path/to/this/repo/variants/esp32/tlora-dual variants/esp32/
git apply /path/to/this/repo/patches/lr11x0interface-tlora-dual.patch
pio run -e tlora-dual
```

## Flash

Switching firmware families (MeshCore ↔ Meshtastic) needs a **full erase
first** — partition layouts and settings storage differ. Flash the merged
factory image at 0x0 with esptool, antennas attached. First test peer is
the Meshtastic phone app (this node speaks Meshtastic, not MeshCore).
