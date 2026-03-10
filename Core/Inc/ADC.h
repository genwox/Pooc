#ifndef ADC_H
#define ADC_H

#include "stm32l053xx.h"

void ADC_init(ADC_TypeDef* adc, uint8_t resolution, uint8_t channel);


#endif
