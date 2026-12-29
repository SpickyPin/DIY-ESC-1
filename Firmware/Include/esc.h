
// Headers from "esc.c" file

#ifndef ESC_H
#define ESC_H

#include <stdint.h>

void ESC_Init(volatile uint16_t *ADC_Buffer);
uint16_t DRV_SPI_Comm(uint16_t message);
void ESC_Fault_Shutdown(void);
void Delay_us(uint16_t us);
void Delay_ms(uint16_t ms);

#endif