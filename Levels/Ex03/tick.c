/* tick.c - Timer0 CTC: 16 MHz / 64 / 250 = 1 kHz -> one interrupt every 1 ms.
 * The ISR counts ms and keeps the clock hh:mm:ss (no RTC crystal on the kit). */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "tick.h"

static volatile uint32_t ticks;
static volatile uint16_t ms;
static volatile uint8_t  hh = 12, mm, ss, newsec;

ISR(TIMER0_COMP_vect)
{
    ticks++;
    if (++ms >= 1000) {
        ms = 0;  newsec = 1;
        if (++ss >= 60) { ss = 0; if (++mm >= 60) { mm = 0; if (++hh >= 24) hh = 0; } }
    }
}

void tick_init(void)
{
    TCCR0 = (1 << WGM01) | (1 << CS01) | (1 << CS00);    /* CTC, clk/64   */
    OCR0  = 249;                                         /* 250 counts    */
    TIMSK |= (1 << OCIE0);
}

uint32_t millis(void)
{
    uint32_t t;
    uint8_t s = SREG;  cli();  t = ticks;  SREG = s;     /* 4-byte copy: atomic */
    return t;
}

uint8_t every(uint32_t *last, uint16_t period)
{
    uint32_t now = millis();
    if (now - *last < period) return 0;
    *last += period;
    if (now - *last >= period) *last = now;              /* far behind: restart */
    return 1;
}

void clock_get(uint8_t *h, uint8_t *m, uint8_t *s)
{
    uint8_t r = SREG;  cli();  *h = hh;  *m = mm;  *s = ss;  SREG = r;
}

void clock_set(uint8_t h, uint8_t m, uint8_t s)
{
    uint8_t r = SREG;  cli();  hh = h;  mm = m;  ss = s;  ms = 0;  SREG = r;
}

uint8_t clock_new_second(void)
{
    uint8_t r = SREG;  cli();  uint8_t n = newsec;  newsec = 0;  SREG = r;
    return n;
}
