/* sensors.h - ADC (moisture PA0, light PA3), DHT11 (PA2), PIR (PA1) */
#ifndef SENSORS_H
#define SENSORS_H
#include <stdint.h>

#define CH_MOIST 0
#define CH_LIGHT 3

void     adc_init(void);
uint16_t adc_read(uint8_t ch);                     /* 0..1023                     */
uint16_t adc_mv(uint8_t ch);                       /* 0..5000 mV (AVCC = 5 V)     */
uint8_t  to_percent(uint16_t raw, uint16_t raw0, uint16_t raw100);  /* calibrated 0..100 % */

enum { DHT_OK = 0, DHT_NO_RESPONSE, DHT_TIMEOUT, DHT_CHECKSUM };
void     dht11_init(void);                         /* also starts Timer1 (0.5 us) */
void     dht11_start(void);                        /* pull the line low (>= 18 ms) */
uint8_t  dht11_finish(uint8_t *temp, uint8_t *hum);/* release + read the 40 bits  */
uint8_t  dht11_read(uint8_t *temp, uint8_t *hum);  /* blocking: start, 20 ms, finish */

void     pir_init(void);
uint8_t  pir_read(void);                           /* 1 = motion                  */
#endif
