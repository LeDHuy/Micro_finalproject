/* lcd.h - text LCD 16x2 (HD44780), 4-bit, on PORT D
 *   RS = PD0, RW = PD1, E = PD2, D4..D7 = PD4..PD7   (PD3 is NOT touched) */
#ifndef LCD_H
#define LCD_H
#include <stdint.h>

void lcd_init(void);
void lcd_cmd(uint8_t c);
void lcd_data(uint8_t d);
void lcd_clear(void);
void lcd_goto(uint8_t row, uint8_t col);
void lcd_puts(const char *s);
void lcd_printf(uint8_t row, const char *fmt, ...);   /* whole line, padded to 16 */
void lcd_printf_P(uint8_t row, const char *fmt, ...); /* same, format in FLASH: PSTR("...") */
void lcd_defchar(uint8_t code, const uint8_t rows[8]); /* custom character 0..7    */
#endif
