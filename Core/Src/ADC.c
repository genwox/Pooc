#include "ADC.h"
#include "stm32l053xx.h"

void ADC_init(ADC_TypeDef* adc, uint8_t resolution, uint8_t channel) {
  //Activer l'horloge de l'ADC
  RCC->APB2ENR |= RCC_APB2ENR_ADCEN;

  // Choix du mode de l'horloge
  adc->CFGR2 |= (1 << 4);


  //Activation de la conversion en continu
  adc->CFGR1 |= ADC_CFGR1_CONT;

  //résolution
  adc->CFGR1 &= ~ADC_CFGR1_RES;
  if (resolution == 12) {
    // RES = 00 (12 bits)
  } else if (resolution == 10) {
    adc->CFGR1 |= ADC_CFGR1_RES_0; // RES = 01 (10 bits)
  } else if (resolution == 8) {
    adc->CFGR1 |= ADC_CFGR1_RES_1; // RES = 10 (8 bits)
  } else if (resolution == 6) {
    adc->CFGR1 |= ADC_CFGR1_RES; // RES = 11 (6 bits)
  }

  //Sélection du canal
  adc->CHSELR = (1 << channel);
  //Activation du convertisseur et lancement de la conversion
  adc->CR |= ADC_CR_ADEN;
  adc->CR |= ADC_CR_ADSTART;
}
