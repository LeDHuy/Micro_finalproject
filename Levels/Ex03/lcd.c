/* lcd.c - HD44780 driver for the kit LCD on PORT D (same steps as Lab 2)
 * PD3 is used by another device (LED9 / L298N IN4) and may be changed by an
 * interrupt, so every read-modify-write of PORTD is done with interrupts off. */
#include <avr/io.h>
#include <util/delay.h>
#include <util/atomic.h>
#include <stdarg.h>
#include <stdio.h>
#include "lcd.h"

#define RS PD0
#define RW PD1
#define E  PD2

static void nibble(uint8_t v)                  /* high 4 bits of v -> D7..D4 */
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) {
        PORTD = (PORTD & 0x0F) | (v & 0xF0);
        PORTD |= (1 << E);
    }
    _delay_us(1);                              /* E high >= 450 ns          */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { PORTD &= ~(1 << E); }
}

static void send(uint8_t v, uint8_t rs)
{
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { if (rs) PORTD |= (1 << RS); else PORTD &= ~(1 << RS); }
    nibble(v);
    nibble(v << 4);
    _delay_us(50);                             /* most instructions: 37 us  */
}

void lcd_cmd(uint8_t c)  { send(c, 0); if (c < 4) _delay_ms(2); }   /* clear/home 1.52 ms */
void lcd_data(uint8_t d) { send(d, 1); }
void lcd_clear(void)     { lcd_cmd(0x01); }

void lcd_init(void)
{
    DDRD |= 0xF7;                              /* PD0-2, PD4-7 out, PD3 unchanged */
    ATOMIC_BLOCK(ATOMIC_RESTORESTATE) { PORTD &= ~((1 << RS) | (1 << RW) | (1 << E)); }
    _delay_ms(20);
    nibble(0x30); _delay_ms(5);
    nibble(0x30); _delay_ms(1);
    nibble(0x30); _delay_ms(1);
    nibble(0x20); _delay_ms(1);                /* 4-bit mode                */
    lcd_cmd(0x28);                             /* 2 lines, 5x8              */
    lcd_cmd(0x0C);                             /* display on, cursor off    */
    lcd_cmd(0x06);                             /* entry: cursor right       */
    lcd_cmd(0x01);
}

void lcd_goto(uint8_t row, uint8_t col) { lcd_cmd(0x80 | ((row ? 0x40 : 0) + col)); }
void lcd_puts(const char *s)            { while (*s) lcd_data(*s++); }

void lcd_printf(uint8_t row, const char *fmt, ...)
{
    char b[17];
    va_list ap;
    va_start(ap, fmt);
    uint8_t n = vsnprintf(b, sizeof b, fmt, ap);
    va_end(ap);
    if (n > 16) n = 16;
    while (n < 16) b[n++] = ' ';               /* overwrite old text: no clear, no flicker */
    b[16] = 0;
    lcd_goto(row, 0);
    lcd_puts(b);
}

void lcd_printf_P(uint8_t row, const char *fmt, ...)   /* fmt = PSTR("..."): saves SRAM */
{
    char b[17];
    va_list ap;
    va_start(ap, fmt);
    uint8_t n = vsnprintf_P(b, sizeof b, fmt, ap);
    va_end(ap);
    if (n > 16) n = 16;
    while (n < 16) b[n++] = ' ';
    b[16] = 0;
    lcd_goto(row, 0);
    lcd_puts(b);
}

void lcd_defchar(uint8_t code, const uint8_t rows[8])
{
    lcd_cmd(0x40 | (code << 3));               /* CGRAM address of this character */
    for (uint8_t i = 0; i < 8; i++) lcd_data(rows[i]);
    lcd_cmd(0x80);                             /* back to DDRAM                    */
}
