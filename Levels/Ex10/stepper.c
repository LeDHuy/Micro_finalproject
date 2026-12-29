/* stepper.c - L298N full-step driver with ramp, Timer2 CTC interrupt
 * Timer2: clk/1024 = 15 625 Hz; OCR2 = 15625 / rate - 1
 *   100 steps/s -> OCR2 = 155,   300 steps/s -> OCR2 = 51                 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include "stepper.h"

#define OCR_OF(rate) (15625UL / (rate) - 1)
#define OCR_SLOW  OCR_OF(STEP_RATE_START)
#define OCR_FAST  OCR_OF(STEP_RATE_MAX)
#define RAMP      2              /* OCR2 change per step: ramp of ~52 steps */

static const uint8_t full[4] = { 0b1010, 0b0110, 0b0101, 0b1001 };
static volatile int16_t pos, target;
static volatile uint8_t moving;
static uint8_t phase, ocr;

void stepper_coils(uint8_t p)            /* p = IN1 IN2 IN3 IN4 (bit3..bit0) */
{
    uint8_t b = 0;
    if (p & 8) b |= (1 << PB5);          /* IN1 */
    if (p & 4) b |= (1 << PB6);          /* IN2 */
    if (p & 2) b |= (1 << PB7);          /* IN3 */
    uint8_t s = SREG;  cli();            /* PORTD is shared with the LCD    */
    PORTB = (PORTB & 0x1F) | b;          /* IN1..IN3 in ONE write           */
    if (p & 1) PORTD |= (1 << PD3); else PORTD &= ~(1 << PD3);   /* IN4 */
    SREG = s;
}

void stepper_init(void)
{
    DDRB |= (1 << PB5) | (1 << PB6) | (1 << PB7);
    DDRD |= (1 << PD3);
    stepper_coils(0);                    /* released                        */
    TCCR2 = (1 << WGM21) | (1 << CS22) | (1 << CS21) | (1 << CS20);  /* CTC, /1024 */
    OCR2  = OCR_SLOW;
}

ISR(TIMER2_COMP_vect)                    /* one step per interrupt          */
{
    int16_t left = target - pos;
    if (left == 0) {                     /* arrived                          */
        stepper_coils(0);  moving = 0;
        TIMSK &= ~(1 << OCIE2);
        return;
    }
    if (left > 0) { phase = (phase + 1) & 3; pos++; }
    else          { phase = (phase - 1) & 3; pos--; left = -left; }
    stepper_coils(full[phase]);
    /* ramp: speed up while far from the target, slow down near it */
    uint8_t steps_to_stop = (OCR_SLOW - ocr) / RAMP;
    if (left <= steps_to_stop + 1) { if ((uint16_t)ocr + RAMP <= OCR_SLOW) ocr += RAMP; }
    else if (ocr >= OCR_FAST + RAMP) ocr -= RAMP;
    OCR2 = ocr;
}

void stepper_goto(int16_t t)
{
    uint8_t s = SREG;  cli();
    target = t;
    if (!moving && target != pos) {
        moving = 1;  ocr = OCR_SLOW;  OCR2 = ocr;  TCNT2 = 0;
        stepper_coils(full[phase]);      /* hold the present phase first     */
        TIFR = (1 << OCF2);
        TIMSK |= (1 << OCIE2);
    }
    SREG = s;
}

void stepper_move(int16_t d)             /* relative to the TARGET: two quick moves add up */
{
    uint8_t s = SREG;  cli();  int16_t t = target;  SREG = s;
    stepper_goto(t + d);
}
uint8_t stepper_busy(void)      { return moving; }

int16_t stepper_pos(void)
{
    uint8_t s = SREG;  cli();  int16_t p = pos;  SREG = s;
    return p;
}

void stepper_stop(void)
{
    uint8_t s = SREG;  cli();
    target = pos;  moving = 0;  TIMSK &= ~(1 << OCIE2);
    stepper_coils(0);
    SREG = s;
}

void stepper_set_pos(int16_t p)
{
    uint8_t s = SREG;  cli();  pos = target = p;  SREG = s;
}
