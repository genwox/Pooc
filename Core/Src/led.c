/*
 * led.c
 *
 *  Created on: Feb 4, 2026
 *      Author: pyrog
 */

#include <stdint.h>
#include "led.h"


void Led_turnOn(LED_TypeDef *led)
{
	led->port->ODR |= (1 << led->pin);

}

void Led_turnOff(LED_TypeDef *led)
{
 led->port->ODR &=  ~(1 << led->pin);
}
void Led_toggle(LED_TypeDef *led)
{
	led->port->ODR ^= (1 << led->pin);

}
uint8_t Led_isOn(LED_TypeDef *led)
{
	return (led->port->ODR & (1 << led->pin) ? 1: 0);
}
uint8_t Led_isOff(LED_TypeDef *led)
{
	return  !(Led_isOn(led));
}

void Led_init(LED_TypeDef* led, GPIO_TypeDef* port, uint8_t pin){
 led->port = port;
 led->pin = pin;

 // Activation de l'horloge sur le port en question
 // 1- Déterminer le numéro du port 0--> GPIOA, 1-->GPIOB, etc.
 uint8_t nb_port;
 nb_port = (uint32_t)((uint32_t*)port - IOPPERIPH_BASE) / (uint32_t)0x400;
 // 2- Activation de l'hologe
 RCC->IOPENR |= 1<<nb_port;

 // Configuration de la pin en sortie
 led->port->MODER &= ~(0b11<<2*pin);
 led->port->MODER |= (0b01<<2*pin);
}




