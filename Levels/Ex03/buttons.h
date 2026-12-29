/* buttons.h - debounced buttons SW4..SW8 with short / long press events
 * Call buttons_task() every 10 ms. Read events with button_get().       */
#ifndef BUTTONS_H
#define BUTTONS_H
#include <stdint.h>

enum {                       /* event codes                                   */
    EV_NONE = 0,
    EV_UP, EV_DOWN, EV_STOP, EV_OK, EV_BACK,        /* short press (UP/DOWN repeat when held) */
    EV_UP_LONG, EV_DOWN_LONG, EV_STOP_LONG, EV_OK_LONG, EV_BACK_LONG   /* held 0.8 s */
};

void     buttons_init(void);
void     buttons_task(void);           /* every 10 ms                          */
uint8_t  button_get(void);             /* next event, EV_NONE if there is none */
uint8_t  button_down(uint8_t sw);      /* 1 while SW (0..4 = UP..BACK) is held  */
const char *button_name(uint8_t ev);   /* "UP", "OK long", ...                  */
#endif
