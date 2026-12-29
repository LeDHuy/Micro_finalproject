/* buttons.c - 5 buttons on PB0..PB4, active LOW (internal pull-ups)
 * Debounce: a button changes state only after 3 equal samples (30 ms).
 * Short press = released before 0.8 s.  Long press = still held at 0.8 s.
 * UP and DOWN repeat every 0.2 s while held (fast setting of values).  */
#include <avr/io.h>
#include "board.h"
#include "buttons.h"

#define LONG_TICKS   80          /* 80 x 10 ms = 0.8 s  */
#define REPEAT_START 50          /* first repeat after 0.5 s */
#define REPEAT_EVERY 20          /* then every 0.2 s    */

static uint8_t hist[5];          /* last samples, 1 = pressed       */
static uint8_t state;            /* debounced state, bit i = pressed */
static uint8_t held[5];          /* how long pressed (x 10 ms)       */
static uint8_t longdone;         /* bit i = long event already sent  */
static uint8_t q[4], qh, qn;     /* small event queue                */

static void put(uint8_t ev) { if (qn < 4) { q[(qh + qn) & 3] = ev; qn++; } }

void buttons_init(void)
{
    DDRB  &= ~SW_MASK;           /* PB0..PB4 inputs  */
    PORTB |=  SW_MASK;           /* pull-ups on      */
}

void buttons_task(void)
{
    uint8_t raw = ~PINB & SW_MASK;                 /* 1 = pressed */
    for (uint8_t i = 0; i < 5; i++) {
        uint8_t bit = 1 << i;
        hist[i] = (hist[i] << 1) | ((raw & bit) ? 1 : 0);
        if ((hist[i] & 7) == 7 && !(state & bit)) {          /* new press      */
            state |= bit;  held[i] = 0;  longdone &= ~bit;
            if (i <= 1) put(EV_UP + i);                       /* UP/DOWN at once */
        } else if ((hist[i] & 7) == 0 && (state & bit)) {    /* release        */
            state &= ~bit;
            if (i > 1 && !(longdone & bit)) put(EV_UP + i);   /* short press    */
        } else if (state & bit) {                             /* still held     */
            if (held[i] < 255) held[i]++;
            if (i <= 1) {                                     /* auto-repeat    */
                if (held[i] >= REPEAT_START && (held[i] - REPEAT_START) % REPEAT_EVERY == 0) put(EV_UP + i);
                if (held[i] == LONG_TICKS) put(EV_UP_LONG + i);
            } else if (held[i] == LONG_TICKS) { longdone |= bit; put(EV_UP_LONG + i); }
        }
    }
}

uint8_t button_get(void)
{
    if (!qn) return EV_NONE;
    uint8_t ev = q[qh];  qh = (qh + 1) & 3;  qn--;
    return ev;
}

uint8_t button_down(uint8_t sw) { return (state >> sw) & 1; }

const char *button_name(uint8_t ev)
{
    static const char *n[] = { "-", "UP", "DOWN", "STOP", "OK", "BACK",
                               "UP long", "DOWN long", "STOP long", "OK long", "BACK long" };
    return ev <= EV_BACK_LONG ? n[ev] : "?";
}
