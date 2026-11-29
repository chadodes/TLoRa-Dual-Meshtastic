// LilyGO T-LoRa Dual (T-ELRS): ESP32-PICO-D4, two LR1121 radios on one SPI bus.
// Radio 1 only — Radio 2 is parked in reset by variant.cpp.

// Radio 1 — LR1121
#define USE_LR1121

#define LORA_SCK 25
#define LORA_MISO 33
#define LORA_MOSI 32
#define LORA_CS 27
#define LORA_RESET 26
#define LORA_DIO1 37 // DIO9 / IRQ
#define LORA_DIO2 36 // BUSY

#define LR1121_IRQ_PIN LORA_DIO1
#define LR1121_NRESET_PIN LORA_RESET
#define LR1121_BUSY_PIN LORA_DIO2
#define LR1121_SPI_NSS_PIN LORA_CS
#define LR1121_SPI_SCK_PIN LORA_SCK
#define LR1121_SPI_MOSI_PIN LORA_MOSI
#define LR1121_SPI_MISO_PIN LORA_MISO

// TCXO on DIO3 at 1.6 V (bench-proven on this board)
#define LR11X0_DIO3_TCXO_VOLTAGE 1.6

// Sub-GHz antenna path is wired to the high-power PA output only
#define LR11X0_FORCE_HP_PA

// Board is LDO-wired (no DCDC inductor); DC-DC mode starves the radio under TX load
#define LR11X0_USE_LDO_REGULATOR

// AT2401 front-end (radio 1) on MCU GPIOs: RX HIGH at rest, TX HIGH while transmitting
#define LR11X0_FEM_TX_PIN 14
#define LR11X0_FEM_RX_PIN 10

// Stage 2: boot-time radio select. The LR1121/FEM pins are the variant.cpp
// globals below (chosen from NVS), not the macros above; LED hooks flash TX/RX.
#define TLORA_DUAL_RADIO_SELECT
#include <stdint.h>
extern uint8_t tloraDualCsPin, tloraDualIrqPin, tloraDualRstPin, tloraDualBusyPin, tloraDualFemTxPin, tloraDualFemRxPin;
void tloraDualLedTx();
void tloraDualLedRx();

// BOOT button (also the download-mode strap, released by the time firmware runs)
#define BUTTON_PIN 0

// Status LED: single WS2812 NeoPixel on GPIO 5
#define HAS_NEOPIXEL
#define NEOPIXEL_COUNT 1
#define NEOPIXEL_DATA 5
#define NEOPIXEL_TYPE (NEO_GRB + NEO_KHZ800)
