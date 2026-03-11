#include "PWM.h"

	void AlternateFunction(GPIO_TypeDef* port, uint8_t pin, uint8_t af) {
	  // 1. Activer l'horloge du port GPIO (calcul du numéro de port : A=0, B=1, C=2…)
	  uint8_t nb_port = ((uint32_t)port - IOPPERIPH_BASE) / 0x400;
	  RCC->IOPENR |= (1U << nb_port);

	  // 2. Configurer la pin en fonction alternative dans le registre MODER
	  port->MODER &= ~(0x03 << (pin * 2));
	  port->MODER |= (0x02 << (pin * 2));

	  // 3. Activer la fonction alternative
	  if (pin < 8) {
	    port->AFR[0] &= ~(0x0F << (pin * 4));
	    port->AFR[0] |= (af << (pin * 4));
	  } else {
	    port->AFR[1] &= ~(0x0F << ((pin - 8) * 4));
	    port->AFR[1] |= (af << ((pin - 8) * 4));
	  }
	}

	void PWM(TIM_TypeDef* timer, uint8_t canal, uint32_t HCLKFrequency, uint32_t PWMFrequency, float duty_cycle) {
	  // 1. Activer l'horloge du timer
	  if (timer == TIM2) {
	    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
	  } else if (timer == TIM21) {
	    RCC->APB2ENR |= RCC_APB2ENR_TIM21EN;
	  } else if (timer == TIM22) {
	    RCC->APB2ENR |= RCC_APB2ENR_TIM22EN;
	  }
	  // 2. Activer le PWM mode 1 dans le registre CCMR1/CCMR2
	  if (canal == 1) {
	    timer->CCMR1 &= ~TIM_CCMR1_OC1M; // Effacer les bits OC1M
	    timer->CCMR1 |= TIM_CCMR1_OC1M_1 | TIM_CCMR1_OC1M_2; // PWM mode 1
	    timer->CCER |= TIM_CCER_CC1E; // Activer la sortie PWM sur le canal 1
	  } else if (canal == 2) {
	    timer->CCMR1 &= ~TIM_CCMR1_OC2M; // Effacer les bits OC2M
	    timer->CCMR1 |= TIM_CCMR1_OC2M_1 | TIM_CCMR1_OC2M_2; // PWM mode 1
	    timer->CCER |= TIM_CCER_CC2E; // Activer la sortie PWM sur le canal 2
	  }

	  // 3. Déterminer la valeur du registre d'auto-reload (ARR) et du prescaler (PSC)
	  uint32_t ARR_value = HCLKFrequency / PWMFrequency - 1;
	  uint16_t PSC_value = 0; // Initialement pas de prescaler

	  if (ARR_value > 65535) {
	    PSC_value = 999; // Prescaler de 1000
	    ARR_value = HCLKFrequency / (PWMFrequency * 1000) - 1;
	  }

	  timer->PSC = PSC_value;
	  timer->ARR = ARR_value;

	  // 4. Déterminer la valeur du registre de comparaison (CCR1 ou CCR2)
	  uint32_t CCR_value = (uint32_t)(duty_cycle * ARR_value);
	  if (canal == 1) {
	    timer->CCR1 = CCR_value;
	  } else if (canal == 2) {
	    timer->CCR2 = CCR_value;
	  }

	  // 5. Activer le timer
	  timer->CR1 |= TIM_CR1_CEN;
	}

/*
 * PWM.c
 *
 *  Created on: Mar 4, 2026
 *      Author: pyrog
 */


