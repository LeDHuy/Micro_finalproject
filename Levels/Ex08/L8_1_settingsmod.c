
/* L8_1_settings.c - EEPROM settings with configurable siren time.
 *
 * UP/DOWN : Change selected setting.
 * OK      : Switch between pump threshold and siren time.
 * BACK    : Save settings.
 * BACK long: Restore and save factory defaults.
 */

#include <avr/io.h>
#include <avr/interrupt.h>
#include <stdint.h>

#include "lcd.h"
#include "tick.h"
#include "buttons.h"
#include "store.h"

int main(void)
{
    lcd_init();
    tick_init();
    buttons_init();

    uint8_t from_ee = store_load();

    sei();

    uint32_t tB = 0;

    uint8_t saved = 1;
    uint8_t redraw = 1;

    /* 0 = pump threshold, 1 = siren duration */
    uint8_t selected = 0;

    while (1)
    {
        if (every(&tB, 10))
        {
            buttons_task();

            uint8_t event = button_get();

            switch (event)
            {
                case EV_UP:

                    if (selected == 0)
                    {
                        if (cfg.moist_on < cfg.moist_off - 5)
                            cfg.moist_on++;
                    }
                    else
                    {
                        if (cfg.siren_time < 120)
                            cfg.siren_time++;
                    }

                    saved = 0;
                    redraw = 1;
                    break;

                case EV_DOWN:

                    if (selected == 0)
                    {
                        if (cfg.moist_on > 5)
                            cfg.moist_on--;
                    }
                    else
                    {
                        if (cfg.siren_time > 10)
                            cfg.siren_time--;
                    }

                    saved = 0;
                    redraw = 1;
                    break;

                case EV_OK:

                    /* Select the other setting */
                    selected ^= 1;
                    redraw = 1;
                    break;

                case EV_BACK:

                    /* Save both settings */
                    store_save();

                    saved = 1;
                    from_ee = 1;
                    redraw = 1;
                    break;

                case EV_BACK_LONG:

                    /* Restore factory defaults */
                    store_defaults();
                    store_save();

                    selected = 0;
                    saved = 1;
                    from_ee = 1;
                    redraw = 1;
                    break;

                default:
                    break;
            }
        }

        if (redraw)
        {
            redraw = 0;

            lcd_printf(0, "From %s",
                       from_ee ? "EEPROM" : "DEFAULTS");

            if (selected == 0)
            {
                lcd_printf(1, "Pump ON <%2u%% %s",
                           cfg.moist_on,
                           saved ? "" : "*");
            }
            else
            {
                lcd_printf(1, "Siren: %3u s %s",
                           cfg.siren_time,
                           saved ? "" : "*");
            }
        }
    }
}

