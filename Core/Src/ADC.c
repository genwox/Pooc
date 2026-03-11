#include "ADC.h"
#include "stm32l053xx.h"

void ADC_init(ADC_TypeDef* adc, uint8_t resolution, uint8_t channel) {

  /* ── Pin GPIO en mode analogique (MODER=11) ─────────────────────────────
   * Sans ça, le buffer d'entrée numérique reste actif → bruit sur la mesure.
   * Valable pour les canaux PA0..PA7 (canal N = PA N dans ce projet).      */
  RCC->IOPENR |= RCC_IOPENR_GPIOAEN;           /* Horloge GPIOA            */
  GPIOA->MODER |= (3U << (channel * 2u));       /* MODER = 11 = analogique  */

  /* ── Activer l'horloge de l'ADC ──────────────────────────────────────── */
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
  // Calibration — doit être effectuée avant d'activer l'ADC (ADEN=0 requis)
  adc->CR |= ADC_CR_ADCAL;
  while (adc->CR & ADC_CR_ADCAL);      // attendre fin de calibration

  // Activation du convertisseur
  adc->CR |= ADC_CR_ADEN;
  while (!(adc->ISR & ADC_ISR_ADRDY)); // attendre que l'ADC soit prêt

  // Lancement de la conversion en continu
  adc->CR |= ADC_CR_ADSTART;
}
