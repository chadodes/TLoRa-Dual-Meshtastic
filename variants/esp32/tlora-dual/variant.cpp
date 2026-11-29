#include "configuration.h"
#include <Adafruit_NeoPixel.h>
#include <Arduino.h>
#include <Preferences.h>

// Stage 2: radio pins are picked at boot from NVS ("tlora"/"radio": 1 = indoor
// antenna, 2 = outdoor); the radio patches read these under TLORA_DUAL_RADIO_SELECT.
uint8_t tloraDualCsPin = 27;
uint8_t tloraDualIrqPin = 37;
uint8_t tloraDualRstPin = 26;
uint8_t tloraDualBusyPin = 36;
uint8_t tloraDualFemTxPin = 14;
uint8_t tloraDualFemRxPin = 10; // 0xFF = not wired (Radio 2's RX line is GPIO 9, a flash pin)
uint8_t tloraDualRadio = 1;

namespace
{
constexpr uint8_t kFemNc = 0xFF;
constexpr uint32_t kRadio1Color = 0x282828; // white
constexpr uint32_t kRadio2Color = 0x301400; // amber
constexpr uint32_t kTxColor = 0x300000;     // red
constexpr uint32_t kRxColor = 0x003000;     // green
constexpr int kTickMs = 20;

Adafruit_NeoPixel pixel(1, NEOPIXEL_DATA, NEOPIXEL_TYPE);
volatile int ledTicksLeft = 0;

uint32_t radioColor()
{
    return tloraDualRadio == 2 ? kRadio2Color : kRadio1Color;
}

void ledFlash(uint32_t color, int holdMs)
{
    pixel.setPixelColor(0, color);
    pixel.show();
    ledTicksLeft = holdMs / kTickMs;
}

void parkRadio(uint8_t cs, uint8_t rst, uint8_t femTx)
{
    pinMode(cs, OUTPUT);
    digitalWrite(cs, HIGH);
    pinMode(rst, OUTPUT);
    digitalWrite(rst, LOW);
    pinMode(femTx, OUTPUT);
    digitalWrite(femTx, LOW);
}

void blinkRadioColor(int count)
{
    for (int i = 0; i < count; i++) {
        pixel.setPixelColor(0, radioColor());
        pixel.show();
        vTaskDelay(pdMS_TO_TICKS(180));
        pixel.clear();
        pixel.show();
        vTaskDelay(pdMS_TO_TICKS(120));
    }
}

void variantTask(void *)
{
    blinkRadioColor(3);
    int buttonTicks = 0;
    for (;;) {
        if (ledTicksLeft > 0 && --ledTicksLeft == 0) {
            pixel.clear();
            pixel.show();
        }
        if (digitalRead(BUTTON_PIN) == LOW) {
            // 2 s BOOT hold: flip the NVS radio selection and reboot onto it
            if (++buttonTicks >= 2000 / kTickMs) {
                Preferences prefs;
                prefs.begin("tlora", false);
                prefs.putUChar("radio", tloraDualRadio == 2 ? 1 : 2);
                prefs.end();
                tloraDualRadio = tloraDualRadio == 2 ? 1 : 2;
                blinkRadioColor(3);
                ESP.restart();
            }
        } else
            buttonTicks = 0;
        vTaskDelay(pdMS_TO_TICKS(kTickMs));
    }
}
} // namespace

void tloraDualLedTx()
{
    ledFlash(kTxColor, 150);
}

void tloraDualLedRx()
{
    ledFlash(kRxColor, 150);
}

// Pick the active radio's pins from NVS and park the other one (shared SPI bus):
// CS high, held in reset, FEM TX low. No logging: runs before consoleInit().
void earlyInitVariant()
{
    Preferences prefs;
    prefs.begin("tlora", true);
    tloraDualRadio = prefs.getUChar("radio", 1) == 2 ? 2 : 1;
    prefs.end();
    if (tloraDualRadio == 2) {
        tloraDualCsPin = 13;
        tloraDualIrqPin = 34;
        tloraDualRstPin = 21;
        tloraDualBusyPin = 39;
        tloraDualFemTxPin = 15;
        tloraDualFemRxPin = kFemNc;
        parkRadio(27, 26, 14);
    } else
        parkRadio(13, 21, 15);
    pixel.begin();
}

void lateInitVariant()
{
    xTaskCreate(variantTask, "tloraDual", 4096, nullptr, 1, nullptr);
}
