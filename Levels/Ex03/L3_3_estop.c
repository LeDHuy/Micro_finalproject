/* Level 3, step 3 - emergency stop with INT2 (SW6 on PB2).
 * The ISR reacts within microseconds, even when main is busy; it only
 * sets a flag and switches the outputs off. main shows the state.
 * OK long = reset the emergency (resume).                               */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "board.h"
#include "lcd.h"
#include "buttons.h"
#include "tick.h"

volatile uint8_t estop = 0;

ISR(INT2_vect)
{
    estop = 1;
    leds_show(0);                      /* outputs off at once (later: relays + motor) */
}

static void int2_init(void)            /* falling edge on PB2 (press)    */
{
    GICR   &= ~(1 << INT2);
    MCUCSR &= ~(1 << ISC2);
    GIFR    =  (1 << INTF2);
    GICR   |=  (1 << INT2);
}

int main(void)
{
    leds_init();  lcd_init();  buttons_init();  tick_init();  int2_init();
    sei();
    uint32_t tBtn = 0, tRun = 0, tLcd = 0;
    uint8_t pos = 0;
    while (1) {
        if (every(&tBtn, 10)) { buttons_task(); if (button_get() == EV_OK_LONG && estop) estop = 0; }
        if (every(&tRun, 200) && !estop) { pos = (pos + 1) & 3; leds_show(1 << pos); }  /* "the machine" */
        if (every(&tLcd, 200)) {
            uint8_t h, m, s;  clock_get(&h, &m, &s);
            lcd_printf(0, "%02u:%02u:%02u %s", h, m, s, estop ? "STOPPED" : "RUN");
            lcd_printf(1, estop ? "OK long = resume" : "SW6 = E-STOP");
        }
    }
}
