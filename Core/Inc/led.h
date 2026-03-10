/*
 * led.h
 *
 *  Created on: Feb 4, 2026
 *      Author: pyrog
 */

#ifndef INC_LED_H_
#define INC_LED_H_
#include "gpio.h"

struct  Led  {
   GPIO_TypeDef *port;
    uint16_t pin;
}  typedef LED_TypeDef;

void Led_turnOn(LED_TypeDef *led);
void Led_turnOff(LED_TypeDef *led);
void Led_toggle(LED_TypeDef *led);
uint8_t Led_isOn(LED_TypeDef *led);
uint8_t Led_isOff(LED_TypeDef *led);
void Led_init(LED_TypeDef* led, GPIO_TypeDef* port, uint8_t pin);

#endif /* INC_LED_H_ */
