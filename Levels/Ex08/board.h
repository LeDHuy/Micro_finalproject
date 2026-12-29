/* board.h - MPS kit pin map for the final project (ATmega32A, 16 MHz)
 *
 *  PA0 ADC0  soil moisture (P14)        PA4..PA7  keypad rows    (Level 7+)
 *  PA1       PIR motion    (P12)        PC4..PC7  keypad columns (Level 7+)
 *  PA2       DHT11         (P15)
 *  PA3 ADC3  light sensor  (P16)
 *  PB0..PB4  SW4..SW8 (UP, DOWN, STOP=INT2, OK, BACK), active LOW
 *  PB5 PB6 PB7 PD3  the 4 free pins: LED6..LED9 in Levels 0-5,
 *                   L298N IN1..IN4 from Level 6 on
 *  PC0 RL1 pump   PC1 RL2 fan   PC3 RL3 siren   PC2 RL4 lamp
 *  PD0 RS  PD1 RW  PD2 E  PD4..PD7 D4..D7  text LCD 16x2              */
#ifndef BOARD_H
#define BOARD_H
#include <avr/io.h>

/* ---------------------------------------------------------- buttons */
#define SW_UP    PB0      /* SW4 */
#define SW_DOWN  PB1      /* SW5 */
#define SW_STOP  PB2      /* SW6, also INT2 */
#define SW_OK    PB3      /* SW7 */
#define SW_BACK  PB4      /* SW8 */
#define SW_MASK  0x1F

/* ---------------------------------------------------------- LEDs (Levels 0-5) */
static inline void leds_init(void)
{
    DDRB |= (1 << PB5) | (1 << PB6) | (1 << PB7);
    DDRD |= (1 << PD3);
}
static inline void led_set(uint8_t n, uint8_t on)      /* n = 0..3 -> LED6..LED9 */
{
    if (n < 3) { if (on) PORTB |= (1 << (PB5 + n)); else PORTB &= ~(1 << (PB5 + n)); }
    else       { if (on) PORTD |= (1 << PD3);       else PORTD &= ~(1 << PD3); }
}
static inline void leds_show(uint8_t pattern)          /* bit0 = LED6 ... bit3 = LED9 */
{
    for (uint8_t i = 0; i < 4; i++) led_set(i, pattern & (1 << i));
}
#endif
