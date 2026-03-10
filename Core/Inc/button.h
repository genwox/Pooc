/*
 * button.h
 *
 *  Created on: Feb 4, 2026
 *      Author: pyrog
 */

#ifndef INC_BUTTON_H_
#define INC_BUTTON_H_
#include <stdint.h>
#include "gpio.h"
#include<stm32l0xx_ll_exti.h>
struct button
{
	GPIO_TypeDef* gpioPort;
	 uint8_t pin;
	 uint8_t pull;
} typedef BUTTON_TypeDef;

uint8_t Button_Init(BUTTON_TypeDef* button, GPIO_TypeDef* port, uint8_t pin, uint8_t pull);
uint8_t Button_State(BUTTON_TypeDef* button);
void Button_enableIRQ(BUTTON_TypeDef* button, uint8_t trigger);


#endif /* INC_BUTTON_H_ */
