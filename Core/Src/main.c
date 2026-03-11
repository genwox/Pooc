/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "usart.h"
#include "gpio.h"
#include "button.h"
#include "led.h"
#include "ADC.h"
#include "PWM.h"
#include "keypad.h"
#include "stm32l053xx.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
LED_TypeDef    led;
BUTTON_TypeDef button;
/* last_button_state supprimé : non utilisé */

/* ── Clavier ─────────────────────────────────────────── */
KEYPAD_TypeDef kp;

/* ── UART : envoyer un caractère via ST-Link VCP ──────── */
static void UART_SendChar(char c)
{
    while (!(USART2->ISR & USART_ISR_TXE));
    USART2->TDR = (uint8_t)c;
}

static void UART_SendString(const char *s)
{
    while (*s) UART_SendChar(*s++);
}

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);

/* Button_Led_Polling retiré : remplacé par le polling direct dans while(1) */



/* EXTI2_3_IRQHandler retiré : PB3 est maintenant une sortie clavier (R2), plus d'IRQ */

void EXTI4_15_IRQHandler(void) {

    if ((EXTI->PR & EXTI_PR_PR13) != 0) {
        EXTI->PR |= EXTI_PR_PR13;
        Led_toggle(&led);
    }
}

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_SYSCFG);
  LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  Led_init(&led,  GPIOA, 5);
  Button_Init(&button, GPIOC, 13, LL_GPIO_PULL_NO);

  /* ── PB3 RETIRÉ : conflit avec ligne R2 du clavier ───
   * Button_Init(&button2, GPIOB, 3, LL_GPIO_PULL_DOWN);
   * Button_enableIRQ(&button2, LL_EXTI_TRIGGER_RISING);
   * ─────────────────────────────────────────────────── */

  /* ── Clavier matriciel 4x4 ───────────────────────── */
  GPIO_TypeDef *rows[4] = {GPIOB, GPIOB, GPIOB, GPIOB};
  uint8_t       rpins[4] = {0, 1, 3, 4};        /* PB0, PB1, PB3, PB4 */

  GPIO_TypeDef *cols[4] = {GPIOB, GPIOB, GPIOB, GPIOB};
  uint8_t       cpins[4] = {5, 10, 11, 12};     /* PB5, PB10, PB11, PB12 */

  Keypad_Init(&kp, rows, rpins, cols, cpins);

  UART_SendString("=== TEST PERIPHERIQUES ===\r\n");
  UART_SendString("Bouton B1 (PC13) : appuyer pour allumer LED\r\n");
  UART_SendString("ADC PA0 : valeur affichee toutes les 500 ms\r\n");
  UART_SendString("Seuil alarme : > 2000\r\n\r\n");

  ADC_init(ADC1, 12, 0);
  AlternateFunction(GPIOB, 4, 4);      /* PB4 = D5 = TIM22_CH1 → AF4 */
  PWM(TIM22, 1, 16000000, 50, 0.05f); /* 50 Hz, duty 5% ≈ servo fermé (~1 ms) */


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */


  while (1)
  {
    /* ── TEST SERVO : alterne fermé / ouvert toutes les 2s ──
     * 0.05f ≈ 1 ms = position FERMÉE
     * 0.10f ≈ 2 ms = position OUVERTE
     * ─────────────────────────────────────────────────────── */
    PWM(TIM22, 1, 16000000, 50, 0.025f);  /* 0.5 ms = extrême gauche */
    UART_SendString("SERVO: GAUCHE\r\n");
    LL_mDelay(2000);

    PWM(TIM22, 1, 16000000, 50, 0.075f); /* 1.5 ms = centre */
    UART_SendString("SERVO: CENTRE\r\n");
    LL_mDelay(2000);

    PWM(TIM22, 1, 16000000, 50, 0.125f); /* 2.5 ms = extrême droite */
    UART_SendString("SERVO: DROITE\r\n");
    LL_mDelay(2000);





    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  LL_FLASH_SetLatency(LL_FLASH_LATENCY_0);
  while(LL_FLASH_GetLatency()!= LL_FLASH_LATENCY_0)
  {
  }
  LL_PWR_SetRegulVoltageScaling(LL_PWR_REGU_VOLTAGE_SCALE1);
  while (LL_PWR_IsActiveFlag_VOS() != 0)
  {
  }
  LL_RCC_HSI_Enable();

   /* Wait till HSI is ready */
  while(LL_RCC_HSI_IsReady() != 1)
  {

  }
  LL_RCC_HSI_SetCalibTrimming(16);
  LL_RCC_SetAHBPrescaler(LL_RCC_SYSCLK_DIV_1);
  LL_RCC_SetAPB1Prescaler(LL_RCC_APB1_DIV_1);
  LL_RCC_SetAPB2Prescaler(LL_RCC_APB2_DIV_1);
  LL_RCC_SetSysClkSource(LL_RCC_SYS_CLKSOURCE_HSI);

   /* Wait till System clock is ready */
  while(LL_RCC_GetSysClkSource() != LL_RCC_SYS_CLKSOURCE_STATUS_HSI)
  {

  }

  LL_Init1msTick(16000000);

  LL_SetSystemCoreClock(16000000);
  LL_RCC_SetUSARTClockSource(LL_RCC_USART2_CLKSOURCE_PCLK1);
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
