/* stepper.h - bipolar stepper on an L298N: IN1..IN4 = PB5, PB6, PB7, PD3
 * Timer2 compare interrupt makes one full step per interrupt, with a
 * speed ramp. The coils are released (all inputs 0) when the motor stops. */
#ifndef STEPPER_H
#define STEPPER_H
#include <stdint.h>

#define STEP_RATE_START  100      /* steps/s at start and stop  */
#define STEP_RATE_MAX    300      /* steps/s cruise speed       */

void    stepper_init(void);
void    stepper_goto(int16_t target);    /* absolute position in full steps */
void    stepper_move(int16_t delta);     /* relative to the present target  */
void    stepper_stop(void);              /* emergency: stop now, release    */
int16_t stepper_pos(void);
uint8_t stepper_busy(void);
void    stepper_set_pos(int16_t p);      /* calibration: "this is position p" */
void    stepper_coils(uint8_t pattern);  /* IN1 IN2 IN3 IN4 = bit3..bit0 (Level 6 step 1) */
#endif
