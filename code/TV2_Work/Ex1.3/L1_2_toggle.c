/* Level 1, step 2 - edge detection: each press of SW4 toggles LED6, and the
 * number of presses is shown in binary on LED6..LED9.
 * Try it on the kit: sometimes ONE press counts 2 or 3 -> contact bounce.   */
#include <avr/io.h>
#include "board.h"

int main(void)
{
    leds_init();
    DDRB &= ~(1 << SW_UP);  PORTB |= (1 << SW_UP);
    uint8_t before = 1, count = 0;           /* 1 = released             */
    while (1) {
        uint8_t now = (PINB >> SW_UP) & 1;
        if (before == 1 && now == 0) {       /* falling edge = new press */
            count++;
            leds_show(count & 0x0F);
        }
        before = now;
    }
}
