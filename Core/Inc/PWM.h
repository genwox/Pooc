/*
 * PWM.h
 *
 *  Created on: Mar 4, 2026
 *      Author: pyrog
 */

#ifndef INC_PWM_H_
#define INC_PWM_H_

#include "stm32l053xx.h"

void AlternateFunction(GPIO_TypeDef* port, uint8_t pin, uint8_t af);
void PWM(TIM_TypeDef* timer, uint8_t canal, uint32_t HCLKFrequency, uint32_t PWMFrequency, float
duty_cycle);

#endif /* INC_PWM_H_ */
