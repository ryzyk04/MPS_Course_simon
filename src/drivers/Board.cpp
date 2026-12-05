#include "drivers/Board.h"
#include "Config.h"

#include <avr/io.h>
#ifdef SIMON_AUTONOMOUS
#include <avr/eeprom.h>
#endif

namespace Simon {
namespace Hardware {
namespace {

constexpr uint8_t BUTTONS_B_MASK = _BV(PB0) | _BV(PB1) | _BV(PB2);
constexpr uint8_t BUTTONS_D_MASK = _BV(PD2) | _BV(PD4);

#ifdef SIMON_AUTONOMOUS
uint16_t EEMEM previousSeed = 0xFFFF;
#endif

void channel(uint8_t value, volatile uint8_t &port, uint8_t pin,
             volatile uint8_t &control, uint8_t compareBit, volatile uint8_t &compare)
{
    const uint8_t duty = Config::COMMON_ANODE ? 255 - value : value;
    // Граничные значения задаются GPIO: PWM не даёт идеальный нулевой импульс.
    if (duty == 0 || duty == 255) {
        control &= uint8_t(~_BV(compareBit));
        if (duty) {
            port |= _BV(pin);
        } else {
            port &= uint8_t(~_BV(pin));
        }
    } else {
        compare = duty;
        control |= _BV(compareBit);
    }
}

void debugByte(uint8_t value)
{
    while (!(UCSR0A & _BV(UDRE0))) {}
    UDR0 = value;
}

} // namespace

void beginBoard()
{
    // D8, D9, D10 — кнопки 1–3; D2 и D4 — кнопки 4 и 5.
    DDRB &= uint8_t(~BUTTONS_B_MASK);
    PORTB |= BUTTONS_B_MASK;
    DDRD &= uint8_t(~BUTTONS_D_MASK);
    PORTD |= BUTTONS_D_MASK;

    // TM1637: A1 (CLK), A2 (DIO), открытый сток.
    DDRC &= uint8_t(~(_BV(PC1) | _BV(PC2)));
    PORTC &= uint8_t(~(_BV(PC1) | _BV(PC2)));

    // Сначала безопасный уровень RGB, затем включение выходов.
    if (Config::COMMON_ANODE) {
        PORTD |= _BV(PD3) | _BV(PD5) | _BV(PD6);
    } else {
        PORTD &= uint8_t(~(_BV(PD3) | _BV(PD5) | _BV(PD6)));
    }
    DDRD |= _BV(PD3) | _BV(PD5) | _BV(PD6) | _BV(PD7);
    PORTD &= uint8_t(~_BV(PD7));

    // Timer0 fast PWM на D5/D6, Timer2 phase-correct PWM на D3.
    // Источник миллисекунд вынесен на Timer1.
    TCCR0A = _BV(WGM00) | _BV(WGM01);
    TCCR0B = _BV(CS01) | _BV(CS00);
    TIMSK0 = 0;
    TCCR2A = _BV(WGM20);
    TCCR2B = _BV(CS22);
    TIMSK2 = 0;
    setRgb(0, 0, 0);

    UCSR0A = _BV(U2X0);
    UBRR0H = 0;
    UBRR0L = 16; // 115200 бод при 16 МГц, погрешность +2.1%.
    UCSR0B = _BV(TXEN0);
    UCSR0C = _BV(UCSZ01) | _BV(UCSZ00);
}

#ifdef SIMON_AUTONOMOUS
uint16_t randomSeed()
{
    const uint16_t previous = eeprom_read_word(&previousSeed);
    uint32_t state = (uint32_t(previous) << 16) | 1U;

    // На свободном A0 собираем шум АЦП. Предыдущий сид позволяет менять
    // раскладку даже при одинаковых отсчётах после нескольких сбросов.
    ADMUX = _BV(REFS0);
    ADCSRA = _BV(ADEN) | _BV(ADPS2) | _BV(ADPS1) | _BV(ADPS0);
    for (uint8_t sample = 0; sample < 32; ++sample) {
        ADCSRA |= _BV(ADSC);
        while (ADCSRA & _BV(ADSC)) {}
        state = (state ^ ADC) * 16777619UL;
    }
    ADCSRA = 0;

    uint16_t seed = (state ^ (state >> 16)) % 10000UL;
    if (seed == previous) {
        seed = (seed + 1) % 10000;
    }
    eeprom_update_word(&previousSeed, seed);
    return seed;
}
#endif

uint8_t readButtons()
{
    const uint8_t pressedB = uint8_t(~PINB);
    const uint8_t pressedD = uint8_t(~PIND);
    return (pressedB & BUTTONS_B_MASK)
        | ((pressedD & _BV(PD2)) << 1) // Кнопка 4 → бит 3.
        | (pressedD & _BV(PD4));       // Кнопка 5 → бит 4.
}

void setRgb(uint8_t red, uint8_t green, uint8_t blue)
{
    channel(red, PORTD, PD3, TCCR2A, COM2B1, OCR2B);
    channel(green, PORTD, PD5, TCCR0A, COM0B1, OCR0B);
    channel(blue, PORTD, PD6, TCCR0A, COM0A1, OCR0A);
}

void debugStage(uint8_t stage, const uint8_t *buttons, uint8_t length)
{
    if (!Config::DEBUG_SOLUTION) {
        return;
    }

    debugByte('S');
    debugByte('1' + stage);
    debugByte(':');
    for (uint8_t i = 0; i < length; ++i) {
        debugByte('0' + buttons[i]);
    }
    debugByte('\r');
    debugByte('\n');
}

} // namespace Hardware
} // namespace Simon
