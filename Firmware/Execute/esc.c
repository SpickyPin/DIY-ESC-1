
// ESC power commands, motor driver controls

#include "stm32f051x8.h"
#include <stdint.h>

void DRV_SPI_Transfer(uint16_t message){

    // Write nSCS high
    GPIOB->BSRR = (1 << 22);

    // Send configuration message to DRV
    while(!(SPI1->SR & 2)); // Wait until TX is empty
    *(volatile uint16_t *)&SPI1->DR = message;
    while(!(SPI1->SR & 1)); // Wait for response

    // Receive message back
    uint16_t response = (uint16_t)SPI1->DR & 0x07FF;
    while(SPI1->SR & (1 << 7)); // Wait for BSY flag

    if(response != message){
        // Write error
        // Code fix, most likely just loop
    }

    // Set nSCS low
    GPIOB->BSRR = (1 << 6);

}

void ESC_Init(volatile uint16_t *DMA_Write){
    // Disable motor driver via ENABLE pin & set nSCS low
    GPIOB->BSRR = (1 << 24) | (1 << 6);
    delay_ms(1); // Sleep time

    // Disable all PWM outputs initially
    TIM1->BDTR &= ~(1 << 15);

    // Enable counter timer, TIM14
    TIM14->CR1 |= 1;

    // Disable ADC, calibrate, renable
    ADC1->CR &= ~(1);
    ADC1->ADCAL |= (1 << 31);
    while((ADC1->CR & (1 << 31)) != 0); // Reads 1 if calibration in progress
            // Add some way to exit if it never does calibrate (after some time)
    ADC1->CR |= (1);

    // Configure DRV via SPI
    SPI1->CR1 |= (1 << 6);
    GPIOB->BSRR = (1 << 9); // Wake DRV
    delay_ms(1);            // Wake time

    DRV_SPI_Transfer((0x02 << 11) | 0x084); // Basic configurations
    DRV_SPI_Transfer((0x03 << 11) | 0x311); // MOSFET high current driver
    DRV_SPI_Transfer((0x04 << 11) | 0x711); // MOSFET low current driver

    GPIOB->BSRR = (1 << 24); // Disable motor driver via ENABLE (optional)
    delay_ms(1); // Sleep time

    // Enable ADC conversion
    ADC1->CR |= (1 << 2);

    // Dshot initialisation
    TIM2->CNT = 0;
    TIM2->SR = 0;
    TIM2->CCER |= (1) | (1 << 4);
    TIM2->DIER |= (1 << 2);
    TIM2->CR1 |= 1;

    // DMA initialisation
    DMA1_Channel1->CCR &= ~(1); // Disable DMA
    DMA1->IFCR = (1);           // Clear flags
    DMA1_Channel1->CPAR = (uint32_t)&ADC1->DR;
    DMA1_Channel1->CMAR = (uint32_t)DMA_Write;
    DMA1_Channel1->CNDTR = 4;
    DMA1_Channel1->CCR |= (1);   // Enable DMA

    // Attach interrupt to FAULT pin (PA6), trigger on falling edge
    RCC->APB2ENR |= (1);
    SYSCFG->EXTICR[1] &= ~(0xF << 8); // Attaching
    EXTI->RTSR &= ~(1 << 6);
    EXTI->FTSR |= (1 << 6);
    EXTI->PR = (1 << 6);
    EXTI->IMR |= (1 << 6);

    // Configure and enable interrupt in NVIC
    NVIC_SetPriority(EXTI4_15_IRQn, 0);
    NVIC_EnableIRQ(EXTI4_15_IRQn);




}

// Delay functions, timer scaled to 1,000,000 Hz 
void delay_us(uint16_t us){
    TIM14->CNT = 0;
    while(TIM14->CNT < us);
}

void delay_ms(uint16_t ms){
    for(uint16_t i = 0; i <= ms; i++){
        delay_us(1000);
    }
}

// Change driver inputs to ensure 6 step commutation is maintained (holy yap)
void ESC_Update(void){
    
}
