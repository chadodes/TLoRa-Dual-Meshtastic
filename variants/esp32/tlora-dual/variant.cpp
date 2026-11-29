#include "configuration.h"
#include <Arduino.h>

// Park Radio 2 (shares Radio 1's SPI bus): CS high, held in reset, FEM TX2 low.
// Its RX switch line is GPIO 9 (a flash pin) and is never touched. No logging:
// earlyInitVariant() runs before consoleInit().
void earlyInitVariant()
{
    pinMode(13, OUTPUT);
    digitalWrite(13, HIGH); // Radio 2 CS — deselected
    pinMode(21, OUTPUT);
    digitalWrite(21, LOW); // Radio 2 RST — held in reset
    pinMode(15, OUTPUT);
    digitalWrite(15, LOW); // AT2401 TX2 — parked
}
