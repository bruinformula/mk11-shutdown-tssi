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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "stm32f1xx_hal.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define FAULT_PIN        GPIO_PIN_8          // PA8 - Input from shutdown board (0V = fault, 3.3V = no fault)
#define FAULT_PORT       GPIOA
#define RED_LED_PIN      GPIO_PIN_7          // PA7 - Red LED PWM output (TIM3 CH2)
#define RED_LED_PORT     GPIOA
#define GREEN_LED_PIN    GPIO_PIN_6          // PA6 - Green LED GPIO output
#define GREEN_LED_PORT   GPIOA
#define BLINK_FREQUENCY  3                   // Red LED blink rate in Hz (2-5 Hz)
#define BLINK_PERIOD     (1000 / (2 * BLINK_FREQUENCY))  // Half-period in ms for 50% duty cycle
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */
TIM_HandleTypeDef htim3;          // Timer 3 handle for PWM on PA7 (red LED)
uint32_t last_blink_time = 0;     // Timestamp of last LED toggle (ms)
uint8_t red_led_state = 0;        // Current red LED state: 0 = OFF, 1 = ON
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);

/* USER CODE BEGIN PFP */
void MX_GPIO_Init(void);
void MX_TIM3_Init(void);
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
  HAL_Init();

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  /* USER CODE BEGIN 2 */
  MX_GPIO_Init();                            // Initialize PA8 (fault input) and PA6 (green LED)
  MX_TIM3_Init();                            // Initialize TIM3 PWM on PA7 (red LED)
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_2); // Start PWM on PA7 - Red LED
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    // Read fault signal from shutdown board on PA8
    // Signal is 0-3.3V (stepped down from 12V via voltage divider on PCB)
    GPIO_PinState fault_status = HAL_GPIO_ReadPin(FAULT_PORT, FAULT_PIN);

    if (fault_status == GPIO_PIN_RESET)  // LOW (0V) = FAULT detected
    {
      // Turn green LED off
      HAL_GPIO_WritePin(GREEN_LED_PORT, GREEN_LED_PIN, GPIO_PIN_RESET);

      // Blink red LED at BLINK_FREQUENCY Hz with 50% duty cycle
      // Toggle every BLINK_PERIOD ms using non-blocking tick comparison
      if (HAL_GetTick() - last_blink_time >= BLINK_PERIOD)
      {
        last_blink_time = HAL_GetTick();       // Reset timer
        red_led_state = !red_led_state;        // Toggle state
        // Set PWM compare: 255 = full brightness ON, 0 = OFF
        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, red_led_state ? 255 : 0);
      }
    }
    else  // HIGH (3.3V) = NO FAULT
    {
      // Turn green LED on
      HAL_GPIO_WritePin(GREEN_LED_PORT, GREEN_LED_PIN, GPIO_PIN_SET);

      // Turn red LED off
      __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_2, 0);

      // Reset blink state so red starts cleanly if fault occurs later
      red_led_state = 0;
      last_blink_time = HAL_GetTick();
    }

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */
}

/**
  * @brief  System Clock Configuration
  *         - Uses internal HSI oscillator (8 MHz)
  *         - PLL multiplies HSI/2 (4 MHz) x16 = 64 MHz system clock
  *         - No external crystal needed
  *         - APB1 divided by 2 (max 36 MHz), APB2 full speed
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSI;     // Use internal oscillator
  RCC_OscInitStruct.HSIState            = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT; // Factory calibration
  RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSI_DIV2;    // PLL input = HSI/2 = 4 MHz
  RCC_OscInitStruct.PLL.PLLMUL          = RCC_PLL_MUL16;             // 4 MHz x16 = 64 MHz
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK
                                   | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;  // Use PLL as system clock
  RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;          // AHB  = 64 MHz
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;            // APB1 = 32 MHz (max 36 MHz)
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;            // APB2 = 64 MHz
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/**
  * @brief  GPIO Initialization
  *         - PA8: digital input for fault signal (pullup = default HIGH = no fault)
  *         - PA6: digital output for green LED
  * @retval None
  */
void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();  // Enable GPIOA peripheral clock

  // PA8 - Fault input with internal pullup
  GPIO_InitStruct.Pin   = FAULT_PIN;
  GPIO_InitStruct.Mode  = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull  = GPIO_PULLUP;      // Floating = HIGH = no fault
  HAL_GPIO_Init(FAULT_PORT, &GPIO_InitStruct);

  // PA6 - Green LED output
  GPIO_InitStruct.Pin   = GREEN_LED_PIN;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GREEN_LED_PORT, &GPIO_InitStruct);

  // Start green LED off
  HAL_GPIO_WritePin(GREEN_LED_PORT, GREEN_LED_PIN, GPIO_PIN_RESET);
}

/**
  * @brief  TIM3 Initialization
  *         - TIM3 Channel 2 -> PA7 (Red LED PWM)
  *         - Prescaler 71 + Period 255 = ~3.9 kHz PWM frequency at 64 MHz
  *         - Compare value 0-255 controls brightness (0=off, 255=full)
  * @retval None
  */
void MX_TIM3_Init(void)
{
  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig     = {0};
  TIM_OC_InitTypeDef sConfigOC              = {0};
  GPIO_InitTypeDef GPIO_InitStruct          = {0};

  __HAL_RCC_TIM3_CLK_ENABLE();   // Enable TIM3 peripheral clock
  __HAL_RCC_GPIOA_CLK_ENABLE();  // Enable GPIOA peripheral clock

  /* Timer base configuration */
  htim3.Instance               = TIM3;
  htim3.Init.Prescaler         = 71;                         // 64 MHz / (71+1) = ~888 kHz timer clock
  htim3.Init.CounterMode       = TIM_COUNTERMODE_UP;
  htim3.Init.Period            = 255;                        // PWM period: 888 kHz / 256 = ~3.9 kHz
  htim3.Init.ClockDivision     = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
  HAL_TIM_Base_Init(&htim3);

  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL; // Use internal clock
  HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig);
  HAL_TIM_PWM_Init(&htim3);

  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode     = TIM_MASTERSLAVEMODE_DISABLE;
  HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig);

  /* PWM output channel configuration */
  sConfigOC.OCMode     = TIM_OCMODE_PWM1;      // PWM mode 1: high when counter < compare
  sConfigOC.Pulse      = 0;                     // Start with LED off
  sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;   // Output high = LED on
  sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
  HAL_TIM_PWM_ConfigChannel(&htim3, &sConfigOC, TIM_CHANNEL_2);  // PA7 - Red LED

  /* Configure PA7 as alternate function push-pull for TIM3 PWM output */
  GPIO_InitStruct.Pin   = GPIO_PIN_7;
  GPIO_InitStruct.Mode  = GPIO_MODE_AF_PP;      // Alternate function push-pull
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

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
