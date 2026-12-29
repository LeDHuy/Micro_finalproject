/* ui.c - LCD user interface: dashboard, menu, settings editor, log, system
 *  HOME (dashboard, 3 pages every 4 s) --OK--> MENU --OK--> a page
 *  BACK = one level up, 30 s without a button = back to HOME            */
#include <avr/pgmspace.h>
#include <stdio.h>
#include "app.h"
#include "lcd.h"
#include "buttons.h"
#include "tick.h"
#include "relay.h"
#include "stepper.h"
#include "store.h"

enum { U_HOME, U_MENU, U_SENS, U_CTRL, U_SEC, U_SET, U_EDIT, U_LOG, U_SYS, U_TEST, U_CAL };
static uint8_t ui = U_HOME, sel, sub, page, blink, idle_s, test_step;
static uint8_t edit_val;
static uint32_t t_page, t_idle, t_test;

static const char *const menu[] = { "Sensors", "Control", "Security", "Settings", "Event log", "System" };
static const char *const sysmenu[] = { "Self-test", "Vent calibrate", "Moist: DRY now", "Moist: WET now", "Factory reset", "About" };

typedef struct { const char *name; uint8_t *p; uint8_t lo, hi; char unit; } item_t;
static uint8_t clk_h, clk_m;
static const item_t items[] = {
    { "Pump ON below",  &cfg.moist_on,   5,  90, '%' }, { "Pump OFF above", &cfg.moist_off, 10,  95, '%' },
    { "Fan ON above",   &cfg.fan_on,    15,  50, 'C' }, { "Fan OFF below",  &cfg.fan_off,   10,  45, 'C' },
    { "Lamp ON below",  &cfg.dark_on,    0,  90, '%' }, { "Lamp OFF above", &cfg.dark_off,   5,  95, '%' },
    { "Vent opens >",   &cfg.vent_temp, 15,  45, 'C' }, { "Water at hour",  &cfg.water_h,    0,  23, 'h' },
    { "Water at min",   &cfg.water_m,    0,  59, 'm' }, { "Water for",      &cfg.water_s,    0, 250, 's' },
    { "Pump max ON",    &cfg.pump_max_s, 5, 250, 's' }, { "Clock hour",     &clk_h,          0,  23, 'h' },
    { "Clock minute",   &clk_m,          0,  59, 'm' } };
#define N_ITEMS (sizeof items / sizeof items[0])

/* ------------------------------------------------------------ custom characters */
static void chars_init(void)
{
    for (uint8_t c = 0; c < 5; c++) {                      /* 0..4: bar of 1..5 columns */
        uint8_t row = (0x1F << (4 - c)) & 0x1F, r[8];
        for (uint8_t i = 0; i < 8; i++) r[i] = row;
        lcd_defchar(c, r);
    }
    static const uint8_t lock[8] = { 0x0E, 0x11, 0x11, 0x1F, 0x1B, 0x1B, 0x1F, 0x00 };  /* 5: armed */
    static const uint8_t drop[8] = { 0x04, 0x04, 0x0E, 0x0E, 0x1F, 0x1F, 0x0E, 0x00 };  /* 6: pump  */
    static const uint8_t bell[8] = { 0x04, 0x0E, 0x0E, 0x0E, 0x1F, 0x00, 0x04, 0x00 };  /* 7: alarm */
    lcd_defchar(5, lock);  lcd_defchar(6, drop);  lcd_defchar(7, bell);
}

static void bar(uint8_t row, char tag, uint8_t pct)
{
    uint8_t steps = pct / 2;                               /* 10 cells x 5 = 50 steps */
    lcd_goto(row, 0);  lcd_data(tag);  lcd_data(' ');
    for (uint8_t i = 0; i < 10; i++) {
        if (steps >= 5)     { lcd_data(4);  steps -= 5; }
        else if (steps > 0) { lcd_data(steps - 1);  steps = 0; }
        else                  lcd_data(' ');
    }
    char p[5];  snprintf_P(p, sizeof p, PSTR("%3u%%"), pct);  lcd_puts(p);
}

void ui_init(void) { chars_init(); t_page = t_idle = millis(); }

static const char *mode_name(uint8_t m) { return m == M_AUTO ? "AUTO" : m == M_ON ? "ON  " : "OFF "; }
static const char *onoff(uint8_t v)     { return v ? "ON " : "off"; }

/* ------------------------------------------------------------ events */
void ui_event(uint8_t ev)
{
    idle_s = 0;
    if (ev == EV_BACK && ui != U_HOME && ui != U_EDIT && ui != U_CAL && ui != U_TEST) {
        ui = (ui == U_MENU) ? U_HOME : U_MENU;  sub = 0;  return;
    }
    switch (ui) {
    case U_HOME:
        if (ev == EV_OK_LONG && sys.estop) { sys.estop = 0; log_add(EVT_ESTOP, 0); }
        else if (ev == EV_OK) { ui = U_MENU; }
        else if (ev == EV_UP)   page = (page + 2) % 3;
        else if (ev == EV_DOWN) page = (page + 1) % 3;
        t_page = millis();
        break;
    case U_MENU:
        if (ev == EV_UP)   sel = (sel + 5) % 6;
        if (ev == EV_DOWN) sel = (sel + 1) % 6;
        if (ev == EV_OK) {
            static const uint8_t go[6] = { U_SENS, U_CTRL, U_SEC, U_SET, U_LOG, U_SYS };
            ui = go[sel];  sub = 0;
        }
        break;
    case U_SENS: case U_LOG:
        if (ev == EV_UP && sub) sub--;
        if (ev == EV_DOWN) sub++;                          /* limited when drawing */
        break;
    case U_CTRL:
        if (ev == EV_UP)   sub = (sub + 3) % 4;
        if (ev == EV_DOWN) sub = (sub + 1) % 4;
        if (ev == EV_OK) {
            if (sub < 3) sys.mode[sub] = (sys.mode[sub] + 1) % 3;
            else if (sys.vent_auto) { sys.vent_auto = 0; vent_set(0); }   /* AUTO -> 0 -> 25 ... */
            else if (sys.vent_target >= 100) sys.vent_auto = 1;
            else vent_set(sys.vent_target + 25);
        }
        break;
    case U_SET:
        if (ev == EV_UP)   sub = (sub + N_ITEMS - 1) % N_ITEMS;
        if (ev == EV_DOWN) sub = (sub + 1) % N_ITEMS;
        if (ev == EV_OK) {
            uint8_t s;  clock_get(&clk_h, &clk_m, &s);
            edit_val = *items[sub].p;  ui = U_EDIT;
        }
        break;
    case U_EDIT: {
        const item_t *it = &items[sub];
        if (ev == EV_UP)   edit_val = edit_val >= it->hi ? it->lo : edit_val + 1;
        if (ev == EV_DOWN) edit_val = edit_val <= it->lo ? it->hi : edit_val - 1;
        if (ev == EV_BACK) ui = U_SET;
        if (ev == EV_OK) {
            *it->p = edit_val;
            if (it->p == &clk_h || it->p == &clk_m) clock_set(clk_h, clk_m, 0);
            else {                                         /* keep the pairs valid */
                if (cfg.moist_off < cfg.moist_on + 5) cfg.moist_off = cfg.moist_on + 5;
                if (cfg.fan_off + 1 > cfg.fan_on)     cfg.fan_off = cfg.fan_on - 1;
                if (cfg.dark_off < cfg.dark_on + 5)   cfg.dark_off = cfg.dark_on + 5;
                store_save();  log_add(EVT_SETTINGS, sub);
            }
            ui = U_SET;
        }
        break; }
    case U_SYS:
        if (ev == EV_UP)   sub = (sub + 5) % 6;
        if (ev == EV_DOWN) sub = (sub + 1) % 6;
        if (ev == EV_OK) {
            if (sub == 0) { ui = U_TEST; test_step = 0; t_test = millis(); sys.testing = 1; }
            if (sub == 1) { ui = U_CAL; sys.vent_auto = 0; }
            if (sub == 2) { cfg.cal_dry = sys.moist_raw; store_save(); }
            if (sub == 3) { cfg.cal_wet = sys.moist_raw; store_save(); }
            if (sub == 4) { store_defaults(); store_save(); log_clear(); log_add(EVT_SETTINGS, 99); }
        }
        break;
    case U_CAL:
        if (ev == EV_UP)   stepper_move(10);
        if (ev == EV_DOWN) stepper_move(-10);
        if (ev == EV_OK)   { stepper_set_pos(0); sys.vent_target = 0; vent_set(0); ui = U_SYS; }
        if (ev == EV_BACK) ui = U_SYS;
        break;
    case U_TEST:
        if (ev == EV_BACK) { relay_all_off(); sys.testing = 0; ui = U_SYS; }
        break;
    }
}

/* ------------------------------------------------------------ self-test (non-blocking) */
static void self_test(void)
{
    if (millis() - t_test < 700) return;
    t_test = millis();
    if (test_step < 4) { relay_all_off(); relay_set(test_step, 1); }    /* each relay 0.7 s */
    else if (test_step == 4) { relay_all_off(); stepper_move(40); }
    else if (test_step == 6) stepper_move(-40);
    if (test_step < 9) test_step++;
}

/* ------------------------------------------------------------ drawing (every 100 ms) */
static uint8_t overlay(void)                               /* line-2 messages with priority */
{
    if (sys.estop)  { lcd_printf_P(1, PSTR("E-STOP! OK long")); return 1; }
    if (sys.lock_s) { lcd_printf_P(1, PSTR("KEYPAD LOCK %2us"), sys.lock_s); return 1; }
    if (sys.pin_shown) {
        static const char st[] = "****";
        lcd_printf_P(1, PSTR("%s %-4s #=OK"), sys.pin_new ? "NEW PIN" : "PIN:", st + 4 - sys.pin_len);
        return 1;
    }
    if (sys.sec == S_ALARM) { lcd_printf_P(1, blink ? PSTR("ALARM! PIN + #") : PSTR("")); return 1; }
    if (sys.sec == S_ENTRY) { lcd_printf_P(1, PSTR("ENTRY %2us PIN!"), sys.sec_t); return 1; }
    return 0;
}

void ui_draw(void)
{
    blink ^= 1;
    if (sys.pin_shown) sys.pin_shown--;
    if (millis() - t_idle >= 1000) { t_idle += 1000; if (++idle_s >= 30 && ui != U_TEST && ui != U_CAL) ui = U_HOME; }
    uint8_t h, m, s;  clock_get(&h, &m, &s);
    switch (ui) {
    case U_HOME: {
        if (millis() - t_page >= 4000) { t_page = millis(); page = (page + 1) % 3; }
        char st = sys.sec == S_ALARM ? 7 : sys.sec >= S_ARMED ? 5 : ' ';
        if (page == 0) {
            static const char *const sh[] = { "OFF", "EXIT", "ARMED", "ENTRY", "ALARM" };
            lcd_printf_P(0, PSTR("%02u:%02u:%02u %c%s"), h, m, s, st, sh[sys.sec]);
            if (overlay()) ;
            else if (sys.dht_fail >= 3) lcd_printf_P(1, PSTR("T--\xDF H--%% M%3u%%"), sys.moist);   /* DHT11 broken */
            else lcd_printf_P(1, PSTR("T%2u\xDF H%2u%% M%3u%%"), sys.temp, sys.hum, sys.moist);
        } else if (page == 1) {
            bar(0, 'M', sys.moist);
            if (!overlay()) bar(1, 'L', sys.light);
        } else {
            lcd_printf_P(0, PSTR("%cP%s F%s L%s"), relay_get(RL_PUMP) ? 6 : ' ', onoff(relay_get(RL_PUMP)),
                         onoff(relay_get(RL_FAN)), onoff(relay_get(RL_LAMP)));
            if (!overlay()) lcd_printf_P(1, PSTR("Vent %3u%% %s  %c"), vent_now(), sys.vent_auto ? "AUTO" : "MAN ", st);
        }
        break; }
    case U_MENU:
        lcd_printf_P(0, PSTR("MENU %u/6"), sel + 1);
        lcd_printf_P(1, PSTR(">%s"), menu[sel]);
        break;
    case U_SENS:
        if (sub > 3) sub = 3;
        if (sub == 0) { lcd_printf_P(0, PSTR("Temp %2u\xDF" "C H%2u%%"), sys.temp, sys.hum);
                        lcd_printf_P(1, sys.dht_fail >= 3 ? PSTR("DHT11 FAILED") : PSTR("DHT11 ok")); }
        if (sub == 1) { lcd_printf_P(0, PSTR("Moisture %3u%%"), sys.moist); lcd_printf_P(1, PSTR("raw %4u"), sys.moist_raw); }
        if (sub == 2) { lcd_printf_P(0, PSTR("Light    %3u%%"), sys.light); lcd_printf_P(1, PSTR("raw %4u"), sys.light_raw); }
        if (sub == 3) { lcd_printf_P(0, PSTR("PIR now %u"), sys.pir);      lcd_printf_P(1, PSTR("motions %u"), sys.motions); }
        break;
    case U_CTRL: {
        static const char *const nm[] = { "Pump", "Fan", "Lamp", "Vent" };
        static const uint8_t rl[] = { RL_PUMP, RL_FAN, RL_LAMP };
        if (sub < 3) {
            lcd_printf_P(0, PSTR("Control: %s"), nm[sub]);
            lcd_printf_P(1, PSTR("%s now %s OK>"), mode_name(sys.mode[sub]), onoff(relay_get(rl[sub])));
        } else {
            lcd_printf_P(0, PSTR("Vent now %3u%%"), vent_now());
            lcd_printf_P(1, PSTR("%s %3u%%  OK>"), sys.vent_auto ? "AUTO" : "SET ", sys.vent_target);
        }
        break; }
    case U_SEC:
        if (sys.sec_t) lcd_printf_P(0, PSTR("%s %us"), security_name(), sys.sec_t);
        else           lcd_printf_P(0, PSTR("%s"), security_name());
        if (!overlay()) lcd_printf_P(1, sys.sec == S_DISARMED ? PSTR("PIN#=arm C=new") : PSTR("PIN# = disarm"));
        break;
    case U_SET: case U_EDIT: {
        const item_t *it = &items[sub];
        uint8_t v = (ui == U_EDIT) ? edit_val : *it->p;
        if (ui == U_SET && it->p == &clk_h) v = h;
        if (ui == U_SET && it->p == &clk_m) v = m;
        lcd_printf_P(0, PSTR("%u.%s"), sub + 1, it->name);
        if (ui == U_EDIT && blink) lcd_printf_P(1, PSTR("  [   ] OK=save"));
        else lcd_printf_P(1, ui == U_EDIT ? PSTR("  [%3u%c] OK=save") : PSTR("  %3u%c   OK=edit"), v, it->unit);
        break; }
    case U_LOG: {
        uint8_t n = log_count();
        if (n && sub >= n) sub = n - 1;
        if (n) {
            logent_t e;  log_get(sub, &e);
            lcd_printf_P(0, PSTR("LOG %2u/%-2u  %02u:%02u"), sub + 1, n, e.h, e.m);
            lcd_printf_P(1, PSTR("%-12s%4u"), log_text(e.code), e.val);
        } else { lcd_printf_P(0, PSTR("LOG 0/0")); lcd_printf_P(1, PSTR("(empty)")); }
        break; }
    case U_SYS:
        lcd_printf_P(0, PSTR("SYSTEM %u/6"), sub + 1);
        if (sub == 5) lcd_printf_P(1, PSTR("SmartGarden " VERSION));
        else lcd_printf_P(1, PSTR(">%s"), sysmenu[sub]);
        break;
    case U_TEST:
        self_test();
        if (test_step < 5)      lcd_printf_P(0, PSTR("TEST relay %u"), test_step);
        else if (test_step < 9) lcd_printf_P(0, PSTR("TEST vent %d"), stepper_pos());
        else                    lcd_printf_P(0, PSTR("TEST done"));
        lcd_printf_P(1, PSTR("T%u M%u L%u %s"), sys.temp, sys.moist, sys.light, sys.dht_fail >= 3 ? "DHT!" : "ok");
        break;
    case U_CAL:
        lcd_printf_P(0, PSTR("CAL vent: jog"));
        lcd_printf_P(1, PSTR("pos %4d OK=shut"), stepper_pos());
        break;
    }
}
