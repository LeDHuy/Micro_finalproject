
/* store.c - EEPROM settings and event log */

#include <avr/eeprom.h>
#include "store.h"
#include "tick.h"

settings_t cfg;

#define EE_CFG  ((void *)0x000)
#define EE_HEAD ((uint8_t *)0x0FE)
#define EE_CNT  ((uint8_t *)0x0FF)
#define EE_LOG  0x100

/* Calculate checksum of all structure bytes except sum */
static uint8_t sum_of(const settings_t *s)
{
    const uint8_t *p = (const uint8_t *)s;
    uint8_t x = 0;

    for (uint8_t i = 0; i < sizeof(*s) - 1; i++)
        x += p[i];

    return x;
}

/* Load factory settings into SRAM */
void store_defaults(void)
{
    static const settings_t d = {
        0xA5,       /* magic */
        30, 45,     /* moisture ON/OFF */
        32, 30,     /* fan ON/OFF */
        25, 35,     /* lamp ON/OFF */
        30,         /* vent temperature */
        6, 0, 20,   /* watering time */
        30,         /* maximum pump ON time */
        880, 380,   /* moisture calibration */
        900, 120,   /* light calibration */
        400,        /* vent full steps */
        "1234",     /* default PIN */
        60,         /* siren duration: 60 seconds */
        0           /* checksum */
    };

    cfg = d;
}

/* Load settings and validate checksum */
uint8_t store_load(void)
{
    eeprom_read_block(&cfg, EE_CFG, sizeof(cfg));

    if (cfg.magic == 0xA5 &&
        (uint8_t)(sum_of(&cfg) + cfg.sum) == 0)
    {
        return 1;
    }

    store_defaults();
    return 0;
}

/* Save only bytes that have changed */
void store_save(void)
{
    cfg.magic = 0xA5;
    cfg.sum = (uint8_t)(0 - sum_of(&cfg));

    eeprom_update_block(&cfg, EE_CFG, sizeof(cfg));
}

/* Add an event to the EEPROM circular buffer */
void log_add(uint8_t code, uint8_t val)
{
    uint8_t head = eeprom_read_byte(EE_HEAD);
    uint8_t cnt = eeprom_read_byte(EE_CNT);
    uint8_t s;

    if (head >= LOG_SIZE)
        head = 0;

    if (cnt > LOG_SIZE)
        cnt = 0;

    logent_t e;

    clock_get(&e.h, &e.m, &s);

    e.code = code;
    e.val = val;

    eeprom_update_block(
        &e,
        (void *)(EE_LOG + 4 * head),
        4
    );

    eeprom_update_byte(EE_HEAD, (head + 1) % LOG_SIZE);

    if (cnt < LOG_SIZE)
        eeprom_update_byte(EE_CNT, cnt + 1);
}

uint8_t log_count(void)
{
    uint8_t c = eeprom_read_byte(EE_CNT);

    return c > LOG_SIZE ? 0 : c;
}

/* i = 0 means newest event */
void log_get(uint8_t i, logent_t *e)
{
    uint8_t head = eeprom_read_byte(EE_HEAD);

    if (head >= LOG_SIZE)
        head = 0;

    uint8_t k = (head + LOG_SIZE - 1 - i) % LOG_SIZE;

    eeprom_read_block(
        e,
        (void *)(EE_LOG + 4 * k),
        4
    );
}

void log_clear(void)
{
    eeprom_update_byte(EE_HEAD, 0);
    eeprom_update_byte(EE_CNT, 0);
}

const char *log_text(uint8_t code)
{
    static const char *t[] = {
        "?",
        "BOOT",
        "PUMP ON",
        "PUMP OFF",
        "FAN ON",
        "FAN OFF",
        "LAMP ON",
        "LAMP OFF",
        "VENT",
        "ARMED",
        "DISARMED",
        "ALARM",
        "PIN FAIL",
        "E-STOP",
        "SENS FAIL",
        "PUMP LIM",
        "SETTINGS"
    };

    return code <= EVT_SETTINGS ? t[code] : "?";
}
