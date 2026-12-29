/* control.c - sensors and the automatic rules of the greenhouse
 *  pump : hysteresis on moisture + daily watering time + safety limits
 *  fan  : hysteresis on temperature; DHT11 broken -> fan ON (fail-safe)
 *  lamp : hysteresis on light; also ON during an alarm
 *  vent : opens 25 % per minute when warm, closes 25 % when cool,
 *         closes completely at night                                       */
#include <avr/io.h>
#include <avr/eeprom.h>
#include "app.h"
#include "tick.h"
#include "sensors.h"
#include "relay.h"
#include "stepper.h"
#include "store.h"

sys_t sys;
static uint16_t m8, l8;                    /* filtered ADC x 8          */
static uint8_t  pir_old, dht_busy, vent_min;
static uint32_t t_dht, t_dht_start;
static uint8_t  pump_min_off = 10;
#define EE_VENT ((uint8_t *)0x0FD)         /* last vent position (%)    */

static uint8_t hyst(uint8_t state, uint8_t x, uint8_t on, uint8_t off)
{
    if (on < off) { if (x < on) return 1; if (x > off) return 0; }
    else          { if (x > on) return 1; if (x < off) return 0; }
    return state;
}

static void out(uint8_t r, uint8_t on, uint8_t ev_on, uint8_t ev_off, uint8_t val)
{
    if (on == relay_get(r)) return;
    relay_set(r, on);
    log_add(on ? ev_on : ev_off, val);     /* every change is logged    */
}

uint8_t vent_now(void)  { return (int32_t)stepper_pos() * 100 / cfg.vent_full; }
void vent_set(uint8_t p)
{
    if (p > 100) p = 100;
    if (p != sys.vent_target) log_add(EVT_VENT, p);
    sys.vent_target = p;
    stepper_goto((int32_t)cfg.vent_full * p / 100);
    eeprom_update_byte(EE_VENT, p);
}

void control_init(void)
{
    m8 = adc_read(CH_MOIST) * 8;  l8 = adc_read(CH_LIGHT) * 8;
    sys.temp = 25;  sys.hum = 50;  sys.vent_auto = 1;
    uint8_t v = eeprom_read_byte(EE_VENT);         /* where did we stop?  */
    if (v > 100) v = 0;
    sys.vent_target = v;
    stepper_set_pos((int32_t)cfg.vent_full * v / 100);
}

void sensors_fast(void)                            /* every 50 ms         */
{
    m8 += adc_read(CH_MOIST) - m8 / 8;  sys.moist_raw = m8 / 8;
    l8 += adc_read(CH_LIGHT) - l8 / 8;  sys.light_raw = l8 / 8;
    sys.moist = to_percent(sys.moist_raw, cfg.cal_dry, cfg.cal_wet);
    sys.light = to_percent(sys.light_raw, cfg.cal_dark, cfg.cal_bright);
    sys.pir = pir_read();
    if (sys.pir && !pir_old) sys.motions++;
    pir_old = sys.pir;
}

void sensors_dht(void)                             /* every 10 ms         */
{
    if (!dht_busy && every(&t_dht, 2000)) { dht11_start(); dht_busy = 1; t_dht_start = millis(); }
    if (dht_busy && millis() - t_dht_start >= 20) {
        uint8_t t, h;
        if (dht11_finish(&t, &h) == DHT_OK) { sys.temp = t; sys.hum = h; sys.dht_fail = 0; }
        else if (sys.dht_fail < 255 && ++sys.dht_fail == 3) log_add(EVT_SENSOR_FAIL, 1);
        dht_busy = 0;
    }
}

void outputs_off(void) { relay_all_off(); stepper_stop(); }

static void pump_rule(void)
{
    uint8_t on = relay_get(RL_PUMP), want = on;
    uint8_t h, m, s;  clock_get(&h, &m, &s);
    if (h == cfg.water_h && m == cfg.water_m && s == 0) sys.water_left_s = cfg.water_s;  /* schedule */
    if (sys.pump_pause_s) sys.pump_pause_s--;
    if (sys.mode[0] == M_ON)       want = 1;
    else if (sys.mode[0] == M_OFF) want = 0;
    else {
        want = hyst(on, sys.moist, cfg.moist_on, cfg.moist_off);
        if (sys.water_left_s) { sys.water_left_s--; if (sys.moist < cfg.moist_off) want = 1; }
    }
    if (on) {                                          /* safety, also in ON mode */
        if (++sys.pump_on_s >= cfg.pump_max_s) {
            want = 0;  sys.pump_pause_s = 60;  sys.water_left_s = 0;
            if (sys.mode[0] == M_ON) sys.mode[0] = M_AUTO;
            log_add(EVT_PUMP_LIMIT, sys.moist);
        }
    } else if (pump_min_off < 255) pump_min_off++;
    if (want && !on && (sys.pump_pause_s || pump_min_off < 10)) want = 0;
    if (want != on) { sys.pump_on_s = 0; pump_min_off = 0; }
    out(RL_PUMP, want, EVT_PUMP_ON, EVT_PUMP_OFF, sys.moist);
}

void control_second(void)
{
    if (sys.estop || sys.testing) return;              /* E-STOP or self-test: rules paused */
    pump_rule();
    /* fan */
    uint8_t fan = relay_get(RL_FAN);
    if (sys.mode[1] == M_AUTO) fan = sys.dht_fail >= 3 ? 1 : hyst(fan, sys.temp, cfg.fan_on, cfg.fan_off);
    else fan = (sys.mode[1] == M_ON);
    out(RL_FAN, fan, EVT_FAN_ON, EVT_FAN_OFF, sys.temp);
    /* lamp */
    uint8_t lamp = relay_get(RL_LAMP);
    if (sys.mode[2] == M_AUTO) lamp = hyst(lamp, sys.light, cfg.dark_on, cfg.dark_off) || sys.sec == S_ALARM;
    else lamp = (sys.mode[2] == M_ON);
    out(RL_LAMP, lamp, EVT_LAMP_ON, EVT_LAMP_OFF, sys.light);
    /* vent: one decision per minute */
    if (sys.vent_auto && ++vent_min >= 60) {
        vent_min = 0;
        uint8_t v = sys.vent_target;
        if (sys.light < cfg.dark_on) v = 0;                         /* night: close */
        else if (sys.temp > cfg.vent_temp && v < 100) v += 25;
        else if (sys.temp + 2 < cfg.vent_temp && v > 0) v -= 25;
        if (v != sys.vent_target) vent_set(v);
    }
}
