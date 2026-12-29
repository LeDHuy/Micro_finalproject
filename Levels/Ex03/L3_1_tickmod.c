
/* Level 3, step 1 - four concurrent tasks using a 1 ms time base.
 *
 * Task A: Button scanning every 10 ms.
 * Task B: LED6 heartbeat toggles every 500 ms.
 * Task C: LCD refresh every 100 ms.
 * Task D: LED7 toggles every 333 ms.
 *
 * LED6 period = 1.000 s.
 * LED7 period = 0.666 s.
 */

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#include "board.h"
#include "lcd.h"
#include "buttons.h"
#include "tick.h"

int main(void)
{
    leds_init();
    lcd_init();
    buttons_init();
    tick_init();

    sei();

    /* Independent timers for the four tasks */
    uint32_t tA = 0;
    uint32_t tB = 0;
    uint32_t tC = 0;
    uint32_t tD = 0;

    uint8_t last = EV_NONE;
    uint8_t beat6 = 0;
    uint8_t beat7 = 0;

    while (1)
    {
        /* Task A: scan buttons every 10 ms */
        if (every(&tA, 10))
        {
            buttons_task();

            uint8_t e = button_get();

            if (e)
                last = e;
        }

        /* Task B: LED6 heartbeat, toggle every 500 ms */
        if (every(&tB, 500))
        {
            beat6 ^= 1;
            led_set(0, beat6);
        }

        /* Task C: update LCD every 100 ms */
        if (every(&tC, 100))
        {
            lcd_printf(0, "t=%lu ms", millis());
            lcd_printf(1, "last: %s", button_name(last));
        }

        /* Task D: LED7, independently toggle every 333 ms */
        if (every(&tD, 333))
        {
            beat7 ^= 1;
            led_set(1, beat7);
        }
    }
}
