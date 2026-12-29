/* keypad.h - 4x4 keypad: rows PA4..PA7, columns PC4..PC7
 * Call keypad_task() every 10 ms; keypad_get() returns a key or 0.     */
#ifndef KEYPAD_H
#define KEYPAD_H
#include <stdint.h>

void keypad_init(void);
void keypad_task(void);          /* every 10 ms: scan + debounce */
char keypad_get(void);           /* '0'..'9', 'A'..'D', '*', '#', or 0 */
#endif
