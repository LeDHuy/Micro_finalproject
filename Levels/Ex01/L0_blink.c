/* Level 0 - board bring-up: LED6 (PB5) blinks at 1 Hz.
 * Proves: toolchain, programmer, 16 MHz clock (1.000 s period), wiring P19. */
#include <avr/io.h>
#include <util/delay.h>
#include "board.h"

int main(void)
{
    leds_init();
    while (1) {
        led_set(0, 1);  _delay_ms(500);
        led_set(0, 0);  _delay_ms(500);
    }
}
