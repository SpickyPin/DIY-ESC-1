
// ESC power commands, motor driver controls

#include "stm32f051x8.h"
#include <stdint.h>

uint16_t DRV_SPI_Comm(uint16_t message){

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
        // Write error, ONLY FOR WRITE NOT READ
        // Code fix, most likely just loop
    }

    // Set nSCS low
    GPIOB->BSRR = (1 << 6);

    return response;
}

void ESC_Init(volatile uint16_t *DMA_Write){
    // Disable motor driver via ENABLE pin & set nSCS low
    GPIOB->BSRR = (1 << 24) | (1 << 6);
    delay_ms(1); // Sleep time

    // Disable all PWM outputs initially
    TIM1->BDTR &= ~(1 << 15);

    // Enable counter timer, TIM14
    TIM14->CR1 |= 1;

    // Disable ADC, calibrate, renable for conversion
    ADC1->CR &= ~(1);
    ADC1->ADCAL |= (1 << 31);
    while((ADC1->CR & (1 << 31)) != 0); // Reads 1 if calibration in progress
            // Add some way to exit if it never does calibrate (after some time)
    ADC1->CR |= (1);
    ADC1->CR |= (1 << 2);

    // Configure DRV via SPI
    SPI1->CR1 |= (1 << 6);
    GPIOB->BSRR = (1 << 9); // Wake DRV
    delay_ms(1);            // Wake time

    (void)DRV_SPI_Comm((0x02 << 11) | 0x084); // Basic configurations
    (void)DRV_SPI_Comm((0x03 << 11) | 0x311); // MOSFET high current driver
    (void)DRV_SPI_Comm((0x04 << 11) | 0x711); // MOSFET low current driver

    GPIOB->BSRR = (1 << 24); // Disable motor driver via ENABLE (optional)
    delay_ms(1); // Sleep time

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

    // Re-enable PWM timers
    TIM1->CR1 |= (1);
    TIM1->BDTR |= (1 << 15);
    (void)DRV_SPI_Comm((0x02 << 11) | 0x080U); // Remove COAST on DRV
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

// If fault detected, disarm motor driver and decode fault message
void ESC_Fault_Shutdown(void){
    // Disable all PWM, write GPIO low
    TIM1->BDTR &= ~(1 << 15);

    // Stop ADC & Dshot conversion
    ADC1->CR |= (1 << 4);
    while(ADC1->CR & (1 << 4));

    ADC1->CR |= (1 << 1);
    while(ADC1->CR & (1 << 1));

    TIM2->DIER &= ~((1 << 1) | (1 << 2));
    TIM2->CCER &= ~((1) | (1 << 4));

    // Read fault message & disable DRV
    uint16_t fault1 = DRV_SPI_Comm((1 << 15));
    uint16_t fault2 = DRV_SPI_Comm((1 << 15) | (1 << 11));
    GPIOB->BSRR = (1 << 24);
        // Code for fault interpretation
}

// 6-Step Commutation
void Motor_Step(uint8_t Step, uint16_t duty){
    static uint16_t prev_duty = 0;

    if(duty != prev_duty){
        TIM1->CCR1 = duty;
        TIM1->CCR2 = duty;
        TIM1->CCR3 = duty;
    }

    switch(Step){
        case 0:     // AH, BL
            TIM1->CCMR1 &= ~((7 << 4) | (7 << 12));
            TIM1->CCMR1 |= (6 << 4) | (5 << 12);

            TIM1->CCMR2 &= ~(7 << 4);

            TIM1->CCER = (1) | (1 << 6);
        break;

        case 1:     // AH, CL
            TIM1->CCMR1 &= ~((7 << 4) | (7 << 12));
            TIM1->CCMR1 |= (6 << 4);

            TIM1->CCMR2 &= ~(7 << 4);
            TIM1->CCMR2 |= (5 << 4);

            TIM1->CCER = (1) | (1 << 10);
        break;

        case 2:     // BH, CL
            TIM1->CCMR1 &= ~((7 << 4) | (7 << 12));
            TIM1->CCMR1 |= (6 << 12);

            TIM1->CCMR2 &= ~(7 << 4);
            TIM1->CCMR2 |= (5 << 4);

            TIM1->CCER = (1 << 4) | (1 << 10);
        break;

        case 3:     // BH, AL
            TIM1->CCMR1 &= ~((7 << 4) | (7 << 12));
            TIM1->CCMR1 |= (5 << 4) | (6 << 12);

            TIM1->CCMR2 &= ~(7 << 4);

            TIM1->CCER = (1 << 4) | (1 << 2);
        break;

        case 4:     // CH, AL
            TIM1->CCMR1 &= ~((7 << 4) | (7 << 12));
            TIM1->CCMR1 |= (5 << 4);

            TIM1->CCMR2 &= ~(7 << 4);
            TIM1->CCMR2 |= (6 << 4);

            TIM1->CCER = (1 << 8) | (1 << 2);
        break;

        case 5:     // CH, BL
            TIM1->CCMR1 &= ~((7 << 4) | (7 << 12));
            TIM1->CCMR1 |= (5 << 12);

            TIM1->CCMR2 &= ~(7 << 4);
            TIM1->CCMR2 |= (6 << 4);

            TIM1->CCER = (1 << 8) | (1 << 6);
        break;

        default:    // Disable output
            TIM1->BDTR &= ~(1U << 15);
            TIM1->CCER = 0;
        break;
    }

    prev_duty = duty;
}
