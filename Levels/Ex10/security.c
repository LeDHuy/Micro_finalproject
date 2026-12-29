/* security.c - home guard: PIN on the keypad, PIR, siren (RL3)
 *  DISARMED --PIN #--> EXIT 10 s --> ARMED --PIR--> ENTRY 10 s --> ALARM
 *  any state --correct PIN #--> DISARMED       3 wrong PINs -> locked 30 s
 *  While DISARMED: 'C' then PIN # = change the PIN.                       */
#include <string.h>
#include "app.h"
#include "relay.h"
#include "store.h"

#define EXIT_S  10
#define ENTRY_S 10
#define SIREN_S 60

static void set_state(uint8_t s, uint8_t t)
{
    sys.sec = s;  sys.sec_t = t;
    if (s == S_ARMED)    log_add(EVT_ARMED, 0);
    if (s == S_DISARMED) { log_add(EVT_DISARMED, 0); relay_set(RL_SIREN, 0); }
    if (s == S_ALARM)    { log_add(EVT_ALARM, 0); if (!sys.estop) relay_set(RL_SIREN, 1); }
}

void security_key(char k)
{
    sys.pin_shown = 50;                               /* show the PIN line for 5 s */
    if (sys.lock_s) return;
    if (k == 'C' && sys.sec == S_DISARMED) { sys.pin_new = 1; sys.pin_len = 0; return; }
    if (k >= '0' && k <= '9' && sys.pin_len < 4) { sys.pin_in[sys.pin_len++] = k; sys.pin_in[sys.pin_len] = 0; return; }
    if (k == '*') { if (sys.pin_len) sys.pin_in[--sys.pin_len] = 0; return; }
    if (k != '#') return;
    if (sys.pin_new) {                                /* new PIN               */
        if (sys.pin_len == 4) { strcpy(cfg.pin, sys.pin_in); store_save(); log_add(EVT_SETTINGS, 9); }
        sys.pin_new = 0;
    } else if (sys.pin_len == 4 && !strcmp(sys.pin_in, cfg.pin)) {
        sys.pin_wrong = 0;
        if (sys.sec == S_DISARMED) set_state(S_EXIT, EXIT_S);
        else                       set_state(S_DISARMED, 0);
    } else {
        log_add(EVT_PIN_FAIL, sys.pin_wrong + 1);
        if (++sys.pin_wrong >= 3) { sys.lock_s = 30; sys.pin_wrong = 0; }
    }
    sys.pin_len = 0;  sys.pin_in[0] = 0;
}

void security_second(void)
{
    if (sys.lock_s) sys.lock_s--;
    if (sys.sec == S_ARMED && sys.pir) set_state(S_ENTRY, ENTRY_S);
    if (sys.sec_t && --sys.sec_t == 0) {
        if (sys.sec == S_EXIT)       set_state(S_ARMED, 0);
        else if (sys.sec == S_ENTRY) set_state(S_ALARM, SIREN_S);
        else if (sys.sec == S_ALARM) relay_set(RL_SIREN, 0);    /* silence, stay in ALARM */
    }
}

const char *security_name(void)
{
    static const char *n[] = { "DISARMED", "EXIT", "ARMED", "ENTRY", "ALARM" };
    return n[sys.sec];
}
