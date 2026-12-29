
/* Level 3, step 2 - Software clock with time setting.
 *
 * OK or long OK: enter setting mode.
 * UP: increase selected field.
 * DOWN: decrease selected field.
 * OK: move to next field.
 * BACK: cancel setting mode.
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

    uint32_t tBtn = 0;
    uint32_t tLcd = 0;
    uint32_t tBeat = 0;

    uint8_t setting = 0;
    uint8_t field = 0;

    uint8_t h = 12;
    uint8_t m = 0;
    uint8_t s = 0;

    uint8_t values[3];

    uint8_t blink = 0;
    uint8_t beat = 0;

    const uint8_t limits[3] = {24, 60, 60};

    while (1)
    {
        /* Button scanning every 10 ms */
        if (every(&tBtn, 10))
        {
            buttons_task();

            uint8_t event = button_get();

            if (!setting)
            {
                /* Enter setting mode */
                if (event == EV_OK || event == EV_OK_LONG)
                {
                    clock_get(&h, &m, &s);

                    values[0] = h;
                    values[1] = m;
                    values[2] = s;

                    setting = 1;
                    field = 0;
                }
            }
            else
            {
                /* Increase selected field */
                if (event == EV_UP)
                {
                    values[field]++;

                    if (values[field] >= limits[field])
                        values[field] = 0;
                }

                /* Decrease selected field */
                else if (event == EV_DOWN)
                {
                    if (values[field] == 0)
                        values[field] = limits[field] - 1;
                    else
                        values[field]--;
                }

                /* Select next field or save */
                else if (event == EV_OK ||
                         event == EV_OK_LONG)
                {
                    field++;

                    if (field >= 3)
                    {
                        clock_set(values[0],
                                  values[1],
                                  values[2]);

                        setting = 0;
                    }
                }

                /* Cancel setting */
                else if (event == EV_BACK)
                {
                    setting = 0;
                }
            }
        }

        /* LED6 heartbeat: toggle every 500 ms */
        if (every(&tBeat, 500))
        {
            beat ^= 1;
            led_set(0, beat);
        }

        /* LCD refresh every 250 ms */
        if (every(&tLcd, 250))
        {
            blink ^= 1;

            if (!setting)
            {
                clock_get(&h, &m, &s);

                lcd_printf(0, "Smart Garden    ");
                lcd_printf(1, "Time %02u:%02u:%02u ",
                           h, m, s);
            }
            else
            {
                char hh[3];
                char mm[3];
                char ss[3];

                hh[0] = '0' + values[0] / 10;
                hh[1] = '0' + values[0] % 10;
                hh[2] = '\0';

                mm[0] = '0' + values[1] / 10;
                mm[1] = '0' + values[1] % 10;
                mm[2] = '\0';

                ss[0] = '0' + values[2] / 10;
                ss[1] = '0' + values[2] % 10;
                ss[2] = '\0';

                if (blink)
                {
                    if (field == 0)
                    {
                        hh[0] = ' ';
                        hh[1] = ' ';
                    }
                    else if (field == 1)
                    {
                        mm[0] = ' ';
                        mm[1] = ' ';
                    }
                    else
                    {
                        ss[0] = ' ';
                        ss[1] = ' ';
                    }
                }

                lcd_printf(0, "Set time        ");
                lcd_printf(1, "%s:%s:%s         ",
                           hh, mm, ss);
            }
        }
    }
}

