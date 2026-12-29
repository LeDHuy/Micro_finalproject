
/* store.h - settings and event log in internal EEPROM */

#ifndef STORE_H
#define STORE_H

#include <stdint.h>

typedef struct {
    uint8_t magic;                 /* 0xA5 = valid */

    uint8_t moist_on;
    uint8_t moist_off;

    uint8_t fan_on;
    uint8_t fan_off;

    uint8_t dark_on;
    uint8_t dark_off;

    uint8_t vent_temp;

    uint8_t water_h;
    uint8_t water_m;
    uint8_t water_s;

    uint8_t pump_max_s;

    uint16_t cal_dry;
    uint16_t cal_wet;

    uint16_t cal_dark;
    uint16_t cal_bright;

    uint16_t vent_full;

    char pin[5];

    uint8_t siren_time;            /* Siren duration: 10-120 seconds */

    uint8_t sum;                   /* Checksum: all bytes add to 0 */

} settings_t;

extern settings_t cfg;

void store_defaults(void);
uint8_t store_load(void);
void store_save(void);

/* Event log: circular buffer of 32 entries */
#define LOG_SIZE 32

enum {
    EVT_BOOT = 1,
    EVT_PUMP_ON,
    EVT_PUMP_OFF,
    EVT_FAN_ON,
    EVT_FAN_OFF,
    EVT_LAMP_ON,
    EVT_LAMP_OFF,
    EVT_VENT,
    EVT_ARMED,
    EVT_DISARMED,
    EVT_ALARM,
    EVT_PIN_FAIL,
    EVT_ESTOP,
    EVT_SENSOR_FAIL,
    EVT_PUMP_LIMIT,
    EVT_SETTINGS
};

typedef struct {
    uint8_t h;
    uint8_t m;
    uint8_t code;
    uint8_t val;
} logent_t;

void log_add(uint8_t code, uint8_t val);
uint8_t log_count(void);
void log_get(uint8_t i, logent_t *e);
void log_clear(void);
const char *log_text(uint8_t code);

#endif
