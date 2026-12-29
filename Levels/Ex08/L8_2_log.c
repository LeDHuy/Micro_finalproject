/* Level 8, step 2 - event log in EEPROM (ring buffer of 32 entries).
 * OK = switch the pump by hand: every change is logged with the time.
 * UP/DOWN scroll through the log (newest first). BACK long = clear log. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "lcd.h"
#include "tick.h"
#include "buttons.h"
#include "relay.h"
#include "store.h"

int main(void)
{
    relay_init();  lcd_init();  tick_init();  buttons_init();
    store_load();
    sei();
    log_add(EVT_BOOT, 0);
    uint32_t tB = 0;
    uint8_t i = 0, redraw = 1;
    while (1) {
        if (every(&tB, 10)) {
            buttons_task();
            switch (button_get()) {
            case EV_OK: {
                uint8_t on = !relay_get(RL_PUMP);
                relay_set(RL_PUMP, on);
                log_add(on ? EVT_PUMP_ON : EVT_PUMP_OFF, 0);
                i = 0;  break; }
            case EV_UP:   if (i) i--; break;
            case EV_DOWN: if (i + 1 < log_count()) i++; break;
            case EV_BACK_LONG: log_clear(); i = 0; break;
            default: continue;
            }
            redraw = 1;
        }
        if (redraw) {
            redraw = 0;
            uint8_t n = log_count();
            lcd_printf(0, "Log %u/%u", n ? i + 1 : 0, n);
            if (n) { logent_t e;  log_get(i, &e);  lcd_printf(1, "%02u:%02u %s", e.h, e.m, log_text(e.code)); }
            else lcd_printf(1, "(empty)");
        }
    }
}
