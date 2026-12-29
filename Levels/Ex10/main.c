/* main.c - SMART GARDEN & HOME GUARD  (MPS kit, ATmega32A @ 16 MHz)
 *
 * One superloop, no delays: every job is a short task that runs when its
 * time has come. Interrupts: Timer0 (1 ms tick + clock), Timer2 (stepper),
 * INT2 (SW6 emergency stop). The watchdog resets the CPU if the loop ever
 * hangs for more than 1 s.
 *
 *   every 10 ms : buttons, keypad, DHT11 state machine
 *   every 50 ms : analog sensors, PIR
 *   every 100 ms: LCD
 *   every 1 s   : control rules, security timers                         */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>
#include "app.h"
#include "tick.h"
#include "lcd.h"
#include "buttons.h"
#include "keypad.h"
#include "sensors.h"
#include "relay.h"
#include "stepper.h"
#include "store.h"

ISR(INT2_vect)                         /* SW6: emergency stop, at once     */
{
    outputs_off();
    sys.estop = 1;
}

static void int2_init(void)
{
    GICR &= ~(1 << INT2);  MCUCSR &= ~(1 << ISC2);  GIFR = (1 << INTF2);  GICR |= (1 << INT2);
}

int main(void)
{
    uint8_t wd = MCUCSR & (1 << WDRF);  /* was the last reset a watchdog reset? */
    MCUCSR = 0;
    wdt_disable();
    relay_init();                       /* outputs safe first               */
    stepper_init();
    lcd_init();
    buttons_init();
    keypad_init();
    adc_init();  dht11_init();  pir_init();
    tick_init();
    uint8_t ok = store_load();
    control_init();
    ui_init();
    int2_init();
    sei();
    log_add(EVT_BOOT, wd ? 2 : ok);     /* 0 defaults, 1 EEPROM ok, 2 watchdog */
    wdt_enable(WDTO_1S);

    uint32_t t10 = 0, t50 = 0, t100 = 0, t1000 = 0;
    while (1) {
        wdt_reset();
        if (every(&t10, 10)) {
            buttons_task();
            uint8_t ev = button_get();
            if (ev) ui_event(ev);
            keypad_task();
            char k = keypad_get();
            if (k) security_key(k);
            sensors_dht();
        }
        if (every(&t50, 50))     sensors_fast();
        if (every(&t100, 100))   ui_draw();
        if (every(&t1000, 1000)) { control_second(); security_second(); }
    }
}
