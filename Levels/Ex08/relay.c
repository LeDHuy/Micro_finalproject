/* relay.c - RL1 pump PC0, RL2 fan PC1, RL3 siren PC3, RL4 lamp PC2 */
#include <avr/io.h>
#include "relay.h"

static const uint8_t bitof[RL_COUNT] = { PC0, PC1, PC3, PC2 };

void relay_init(void)
{
    PORTC &= ~0x0F;                    /* all off BEFORE they become outputs */
    DDRC  |=  0x0F;
}

void relay_set(uint8_t r, uint8_t on)
{
    if (r >= RL_COUNT) return;
    if (on) PORTC |= (1 << bitof[r]); else PORTC &= ~(1 << bitof[r]);
}

uint8_t relay_get(uint8_t r) { return r < RL_COUNT ? (PORTC >> bitof[r]) & 1 : 0; }
void    relay_all_off(void)  { PORTC &= ~0x0F; }

const char *relay_name(uint8_t r)
{
    static const char *n[] = { "Pump", "Fan", "Siren", "Lamp" };
    return r < RL_COUNT ? n[r] : "?";
}
