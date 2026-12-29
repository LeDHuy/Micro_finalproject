/* sensors.c - all sensor drivers of the kit
 * ADC   : AVCC reference, clk/128 = 125 kHz, one conversion = 104 us
 * DHT11 : one-wire protocol, bit times measured with Timer1 (clk/8 = 0.5 us)
 * PIR   : digital output of the PIR module, HIGH = motion                */
#include <avr/io.h>
#include <util/delay.h>
#include "sensors.h"

/* ---------------------------------------------------------------- ADC */
void adc_init(void)
{
    ADMUX  = (1 << REFS0);                                   /* AVCC reference */
    ADCSRA = (1 << ADEN) | (1 << ADPS2) | (1 << ADPS1) | (1 << ADPS0);  /* /128 */
}

uint16_t adc_read(uint8_t ch)
{
    ADMUX = (ADMUX & 0xE0) | (ch & 7);
    ADCSRA |= (1 << ADSC);
    while (ADCSRA & (1 << ADSC)) { }                         /* ~104 us */
    return ADC;
}

uint16_t adc_mv(uint8_t ch) { return (uint32_t)adc_read(ch) * 5000UL / 1024; }

uint8_t to_percent(uint16_t raw, uint16_t raw0, uint16_t raw100)
{                       /* works for sensors whose voltage goes up OR down */
    int32_t p = ((int32_t)raw - raw0) * 100 / ((int32_t)raw100 - raw0);
    if (p < 0) p = 0;
    if (p > 100) p = 100;
    return p;
}

/* ---------------------------------------------------------------- DHT11 on PA2 */
#define DHT_BIT  PA2
#define DHT_IN() (PINA & (1 << DHT_BIT))

void dht11_init(void)
{
    DDRA  &= ~(1 << DHT_BIT);                 /* released: input        */
    PORTA |=  (1 << DHT_BIT);                 /* pull-up                */
    TCCR1A = 0;
    TCCR1B = (1 << CS11);                     /* Timer1 free-running, clk/8 = 2 MHz */
}

void dht11_start(void)
{
    PORTA &= ~(1 << DHT_BIT);
    DDRA  |=  (1 << DHT_BIT);                 /* drive LOW: "start" signal */
}

/* wait while the line is at 'level'; return the time in us, or -1 after max_us */
static int16_t wait_while(uint8_t level, uint16_t max_us)
{
    uint16_t t0 = TCNT1;
    while ((DHT_IN() ? 1 : 0) == level)
        if ((uint16_t)(TCNT1 - t0) > 2 * max_us) return -1;
    return (uint16_t)(TCNT1 - t0) / 2;
}

uint8_t dht11_finish(uint8_t *temp, uint8_t *hum)
{
    uint8_t b[5] = {0, 0, 0, 0, 0};
    DDRA  &= ~(1 << DHT_BIT);                 /* release the line (pull-up -> 1) */
    PORTA |=  (1 << DHT_BIT);
    if (wait_while(1, 100) < 0) return DHT_NO_RESPONSE;   /* sensor pulls low   */
    if (wait_while(0, 100) < 0) return DHT_TIMEOUT;       /* 80 us low          */
    if (wait_while(1, 100) < 0) return DHT_TIMEOUT;       /* 80 us high         */
    for (uint8_t i = 0; i < 40; i++) {
        if (wait_while(0, 80) < 0) return DHT_TIMEOUT;    /* 50 us low          */
        int16_t h = wait_while(1, 100);                    /* 26 us = 0, 70 us = 1 */
        if (h < 0) return DHT_TIMEOUT;
        b[i / 8] <<= 1;
        if (h > 45) b[i / 8] |= 1;
    }
    if ((uint8_t)(b[0] + b[1] + b[2] + b[3]) != b[4]) return DHT_CHECKSUM;
    *hum = b[0];  *temp = b[2];
    return DHT_OK;
}

uint8_t dht11_read(uint8_t *temp, uint8_t *hum)
{
    dht11_start();
    _delay_ms(20);                            /* >= 18 ms                     */
    return dht11_finish(temp, hum);
}

/* ---------------------------------------------------------------- PIR on PA1 */
void    pir_init(void) { DDRA &= ~(1 << PA1); PORTA &= ~(1 << PA1); }   /* input, no pull-up */
uint8_t pir_read(void) { return (PINA >> PA1) & 1; }
