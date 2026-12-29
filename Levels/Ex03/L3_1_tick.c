/* Level 3, step 1 - the 1 ms time base: no more _delay_ms() in the loop.
 * Task A every  10 ms: buttons.      Task B every 500 ms: heartbeat LED6.
 * Task C every 100 ms: LCD shows millis() and the last button event.
 * Proof of multitasking: hold a button, the heartbeat never stops.       */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "board.h"
#include "lcd.h"
#include "buttons.h"
#include "tick.h"

int main(void)
{
    leds_init();  lcd_init();  buttons_init();  tick_init();
    sei();
    uint32_t tA = 0, tB = 0, tC = 0;
    uint8_t last = EV_NONE, beat = 0;
    while (1) {
        if (every(&tA, 10))  { buttons_task(); uint8_t e = button_get(); if (e) last = e; }
        if (every(&tB, 500)) { beat ^= 1; led_set(0, beat); }
        if (every(&tC, 100)) {
            lcd_printf(0, "t=%lu ms", millis());
            lcd_printf(1, "last: %s", button_name(last));
        }
    }
}
