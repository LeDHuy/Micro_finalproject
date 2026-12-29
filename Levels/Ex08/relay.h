/* relay.h - 4 relays on PC0..PC3 (1 = relay on, its LED2..LED5 lights) */
#ifndef RELAY_H
#define RELAY_H
#include <stdint.h>

enum { RL_PUMP = 0, RL_FAN, RL_SIREN, RL_LAMP, RL_COUNT };   /* RL1, RL2, RL3, RL4 */

void    relay_init(void);
void    relay_set(uint8_t r, uint8_t on);
uint8_t relay_get(uint8_t r);
void    relay_all_off(void);
const char *relay_name(uint8_t r);
#endif
