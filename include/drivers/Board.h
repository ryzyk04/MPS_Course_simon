#pragma once

#include <stdint.h>

namespace Simon {
namespace Hardware {

void beginBoard();
void beginClock();
uint32_t millis();
uint32_t micros();
#ifdef SIMON_AUTONOMOUS
uint16_t randomSeed();
#endif
uint8_t readButtons();
void setRgb(uint8_t red, uint8_t green, uint8_t blue);
void debugStage(uint8_t stage, const uint8_t *buttons, uint8_t length);

// Ленты получают GRB-байты с уже применённой яркостью.
// Единственная лента прогресса: 4 WS2812, DIN на D7.
bool showPixels(const uint8_t *data, uint8_t size);
bool showDigits(const uint8_t segments[4]);

// Настройка выводов SDA/SCL. Сам TWI обслуживает общая библиотека.
void prepareTwi();

} // namespace Hardware
} // namespace Simon
