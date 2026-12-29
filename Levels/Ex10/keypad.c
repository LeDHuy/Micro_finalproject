/* keypad.c - full scan of the 4 rows at every call (every 10 ms).
 * The row being read is driven LOW, the other rows are inputs (high
 * impedance), so two keys pressed together can never short two outputs.
 * Columns PC4..PC7 are inputs with pull-ups: a pressed key reads 0.
 * A key is accepted when it is the same in 2 scans in a row (20 ms).   */
#include <avr/io.h>
#include <util/delay.h>
#include "keypad.h"

static const char map[4][4] = { {'1','2','3','A'}, {'4','5','6','B'},
                                {'7','8','9','C'}, {'*','0','#','D'} };
static char cand, last, out;
static uint8_t same;

static void drive_row(uint8_t r)
{
    DDRA  &= 0x0F;  PORTA &= 0x0F;             /* rows: inputs, no pull-up */
    DDRA  |= (1 << (4 + r));                   /* this row: output LOW     */
}

void keypad_init(void)
{
    DDRA  &= 0x0F;  PORTA &= 0x0F;             /* rows released            */
    DDRC  &= 0x0F;  PORTC |= 0xF0;             /* columns: inputs, pull-ups */
}

void keypad_task(void)
{
    char seen = 0;
    for (uint8_t r = 0; r < 4; r++) {
        drive_row(r);
        _delay_us(5);                          /* let the column lines settle */
        uint8_t cols = (~PINC >> 4) & 0x0F;    /* 1 = pressed in this row     */
        for (uint8_t c = 0; c < 4; c++) if (cols & (1 << c)) seen = map[r][c];
    }
    DDRA &= 0x0F;                              /* release all rows            */
    if (seen == cand) { if (same < 2) same++; } else { cand = seen; same = 1; }
    if (same == 2 && cand != last) {           /* stable and changed          */
        if (cand) out = cand;                  /* report the press only       */
        last = cand;
    }
}

char keypad_get(void) { char k = out; out = 0; return k; }
