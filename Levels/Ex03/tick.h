/* tick.h - Timer0 1 ms time base, millis(), periodic tasks and a software clock */
#ifndef TICK_H
#define TICK_H
#include <stdint.h>

void     tick_init(void);                          /* Timer0 CTC 1 ms + interrupt  */
uint32_t millis(void);                             /* ms since reset               */
uint8_t  every(uint32_t *last, uint16_t period);   /* 1 when 'period' ms passed    */
void     clock_get(uint8_t *h, uint8_t *m, uint8_t *s);
void     clock_set(uint8_t h, uint8_t m, uint8_t s);
uint8_t  clock_new_second(void);                   /* 1 once per second            */
#endif
