/* Level 8, step 1 - settings that survive a power cycle (EEPROM + checksum).
 * Line 1 tells where the settings came from: EEPROM or DEFAULTS.
 * UP/DOWN change "pump ON below x %", OK = save to EEPROM,
 * BACK long = factory reset (defaults, saved).
 * Test: change, save, switch the kit off and on: the value is still there. */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "lcd.h"
#include "tick.h"
#include "buttons.h"
#include "store.h"

int main(void)
{
    lcd_init();  tick_init();  buttons_init();
    uint8_t from_ee = store_load();
    sei();
    uint32_t tB = 0;
    uint8_t saved = 1, redraw = 1;
    while (1) {
        if (every(&tB, 10)) {
            buttons_task();
            switch (button_get()) {
            case EV_UP:   if (cfg.moist_on < cfg.moist_off - 5) { cfg.moist_on++; saved = 0; } break;
            case EV_DOWN: if (cfg.moist_on > 5)                 { cfg.moist_on--; saved = 0; } break;
            case EV_OK:   store_save(); saved = 1; from_ee = 1;  break;
            case EV_BACK_LONG: store_defaults(); store_save(); saved = 1; break;
            default: continue;
            }
            redraw = 1;
        }
        if (redraw) {
            redraw = 0;
            lcd_printf(0, "From %s", from_ee ? "EEPROM" : "DEFAULTS");
            lcd_printf(1, "Pump on <%2u%% %s", cfg.moist_on, saved ? "" : "*");
        }
    }
}
