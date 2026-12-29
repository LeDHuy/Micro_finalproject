
/* Level 0 - board bring-up: LED6 (PB5) blinks at 2 Hz.
 * Duty cycle: 25% ON (125 ms), 75% OFF (375 ms).
 * Total period: 500 ms. */

#include <avr/io.h>
#include <util/delay.h>
#include "board.h"

int main(void)
{
    leds_init();

    while (1) {
        led_set(0, 1);
        _delay_ms(125);

        led_set(0, 0);
        _delay_ms(375);
    }
}
