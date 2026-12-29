/* app.h - Smart Garden & Home Guard: shared state of the whole system */
#ifndef APP_H
#define APP_H
#include <stdint.h>

#define VERSION "v1.0"

enum { M_AUTO = 0, M_ON, M_OFF };                    /* output modes              */
enum { S_DISARMED = 0, S_EXIT, S_ARMED, S_ENTRY, S_ALARM };   /* security states */

typedef struct {
    /* sensors (control.c) */
    uint8_t  temp, hum, moist, light, pir;
    uint16_t moist_raw, light_raw;
    uint8_t  dht_fail;               /* reads failed in a row        */
    uint16_t motions;                /* PIR events since reset       */
    /* outputs (control.c) */
    uint8_t  mode[3];                /* pump, fan, lamp: M_AUTO/M_ON/M_OFF */
    uint8_t  vent_auto;              /* 1 = vent follows temperature */
    uint8_t  vent_target;            /* % 0..100                     */
    uint8_t  pump_on_s, pump_pause_s, water_left_s;
    volatile uint8_t estop;          /* set by INT2 (SW6)            */
    uint8_t  testing;                /* 1 = self-test owns the outputs */
    /* security (security.c) */
    uint8_t  sec, sec_t;             /* state and its timer (s)      */
    uint8_t  pin_len, pin_wrong, lock_s;
    char     pin_in[5];
    uint8_t  pin_new;                /* 1 = next PIN typed is the new PIN */
    uint8_t  pin_shown;              /* PIN overlay on the LCD (x 100 ms) */
} sys_t;

extern sys_t sys;

/* control.c */
void control_init(void);
void sensors_fast(void);             /* every 50 ms: ADC, PIR        */
void sensors_dht(void);              /* every 10 ms: DHT state machine */
void control_second(void);           /* every 1 s : all the rules    */
void outputs_off(void);              /* E-STOP                        */
uint8_t vent_now(void);              /* present vent position in %   */
void vent_set(uint8_t pct);
/* security.c */
void security_key(char k);           /* a key from the keypad        */
void security_second(void);          /* every 1 s                    */
const char *security_name(void);
/* ui.c */
void ui_init(void);
void ui_event(uint8_t ev);           /* a button event               */
void ui_draw(void);                  /* every 100 ms                 */
#endif
