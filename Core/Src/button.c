/*
 * button.c
 *
 *  Created on: Feb 4, 2026
 *      Author: pyrog
 */

#include "button.h"

uint8_t Button_Init(BUTTON_TypeDef* button, GPIO_TypeDef* port, uint8_t pin, uint8_t pull)
{
	button->gpioPort = port;
	 button->pin = pin;
	 button->pull = pull;

	 // Activation de l'horloge sur le port en question
	 // 1- Déterminer le numéro du port 0--> GPIOA, 1-->GPIOB, etc.
	 uint8_t nb_port;
	 nb_port = (uint32_t)((uint32_t*)port - IOPPERIPH_BASE) / (uint32_t)0x400;
	 // 2- Activation de l'hologe
	 RCC->IOPENR |= 1<<nb_port;

	 // Configuration de la pin en entrée
	 button->gpioPort->MODER &= ~(0b11 << 2 * pin);
	 // Configuration du type de pull
	 button->gpioPort->PUPDR &= ~(0b11 << 2 * pin);
	 button->gpioPort->PUPDR |= (pull<< 2 * pin);
}

uint8_t Button_State(BUTTON_TypeDef* button)
{
	return (button->gpioPort->IDR & (1 <<  button->pin) ? 1 : 0);
}

void Button_enableIRQ(BUTTON_TypeDef* button, uint8_t trigger)
{

    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;


    uint8_t nb_EXTI = button->pin / 4;


    uint8_t nb_port = ((uint32_t)button->gpioPort - IOPPERIPH_BASE) / 0x400;


    SYSCFG->EXTICR[nb_EXTI] &= ~(0xF << (4 * (button->pin % 4)));
    SYSCFG->EXTICR[nb_EXTI] |=  (nb_port << (4 * (button->pin % 4)));

    EXTI->IMR |= (1U << button->pin);


    EXTI->RTSR &= ~(1U << button->pin);
    EXTI->FTSR &= ~(1U << button->pin);

    switch (trigger)
    {
        case LL_EXTI_TRIGGER_RISING:
            EXTI->RTSR |= (1U << button->pin);
            break;

        case LL_EXTI_TRIGGER_FALLING:
            EXTI->FTSR |= (1U << button->pin);
            break;

        case LL_EXTI_TRIGGER_RISING_FALLING:
            EXTI->RTSR |= (1U << button->pin);
            EXTI->FTSR |= (1U << button->pin);
            break;

        default:
            return;
    }


    if (button->pin < 2)
    {
        NVIC_SetPriority(EXTI0_1_IRQn, 0);
        NVIC_EnableIRQ(EXTI0_1_IRQn);
    }
    else if (button->pin < 4)
    {
        NVIC_SetPriority(EXTI2_3_IRQn, 0);
        NVIC_EnableIRQ(EXTI2_3_IRQn);
    }
    else
    {
        NVIC_SetPriority(EXTI4_15_IRQn, 0);
        NVIC_EnableIRQ(EXTI4_15_IRQn);
    }
}
