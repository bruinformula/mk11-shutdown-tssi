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
#define BLINK_FREQUENCY  2                   // Red LED blink rate in Hz (2-5 Hz)
#define BLINK_PERIOD     (1000 / (2 * BLINK_FREQUENCY))  // Half-period in ms for 50% duty cycle
#define START_UP_GRACE_PERIOD_MS 15000       // 15 seconds startup grace period
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */
/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
TIM_HandleTypeDef htim3;

/* USER CODE BEGIN PV */
TIM_HandleTypeDef htim3;          // Timer 3 handle for PWM on PA7 (red LED)
uint32_t last_blink_time = 0;     // Timestamp of last LED toggle (ms)
uint8_t red_led_state = 0;        // Current red LED state: 0 = OFF, 1 = ON

/* Live Expression Debug Overrides */
uint8_t debug_override = 0;       // 0 = Automatic (FSAE Rules), 1 = Manual Control
uint8_t debug_green = 0;          // Manual Green LED state (0 = OFF, 1 = ON)
uint8_t debug_red = 0;            // Manual Red LED state (0 = OFF, 1 = Flashing)
uint8_t debug_red_solid = 0;      // Manual Red LED state (1 = Solid ON - bypasses flashing)
uint8_t live_input_state = 0;     // 1 = Input Pin is HIGH, 0 = LOW
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_TIM3_Init(void);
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
  MX_GPIO_Init();
  MX_TIM3_Init();
  /* USER CODE BEGIN 2 */
  // Initialization of GPIO and Timers is handled by the auto-generated MX_... functions above.
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if (debug_override)
    {
      /* --- MANUAL DEBUG OVERRIDE MODE --- */
      // Control Green LED
      HAL_GPIO_WritePin(Green_GPIO_GPIO_Port, Green_GPIO_Pin, debug_green ? GPIO_PIN_SET : GPIO_PIN_RESET);

      // Control Red LED (Blinking logic)
      if (debug_red_solid)
      {
        HAL_GPIO_WritePin(Red_GPIO_GPIO_Port, Red_GPIO_Pin, GPIO_PIN_SET);
      }
      else if (debug_red)
      {
        if (HAL_GetTick() - last_blink_time >= BLINK_PERIOD)
        {
          last_blink_time = HAL_GetTick();
          red_led_state = !red_led_state;
          HAL_GPIO_WritePin(Red_GPIO_GPIO_Port, Red_GPIO_Pin, red_led_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
        }
      }
      else
      {
        HAL_GPIO_WritePin(Red_GPIO_GPIO_Port, Red_GPIO_Pin, GPIO_PIN_RESET);
        red_led_state = 0;
        last_blink_time = HAL_GetTick();
      }
    }
    else
    {
      /* --- AUTOMATIC MODE (FSAE RULES) --- */
      // Check if we are still in the 15-second startup grace period
      if (HAL_GetTick() < START_UP_GRACE_PERIOD_MS)
      {
        // Turn green LED on
        HAL_GPIO_WritePin(Green_GPIO_GPIO_Port, Green_GPIO_Pin, GPIO_PIN_SET);

        // Turn red LED off
        HAL_GPIO_WritePin(Red_GPIO_GPIO_Port, Red_GPIO_Pin, GPIO_PIN_RESET);

        // Reset blink state so red starts cleanly if fault occurs later
        red_led_state = 0;
        last_blink_time = HAL_GetTick();
      }
      else
      {
        // Update live monitor
        GPIO_PinState fault_status = HAL_GPIO_ReadPin(Input_GPIO_Port, Input_Pin);
        live_input_state = (fault_status == GPIO_PIN_SET);

        // --- NEW POLARITY: HIGH = FAULT ---
        if (fault_status == GPIO_PIN_SET)
        {
          // Turn green LED off
          HAL_GPIO_WritePin(Green_GPIO_GPIO_Port, Green_GPIO_Pin, GPIO_PIN_RESET);

          // Blink red LED at 2Hz
          if (HAL_GetTick() - last_blink_time >= BLINK_PERIOD)
          {
            last_blink_time = HAL_GetTick();
            red_led_state = !red_led_state;
            HAL_GPIO_WritePin(Red_GPIO_GPIO_Port, Red_GPIO_Pin, red_led_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
          }
        }
        else  // LOW = NO FAULT
        {
          HAL_GPIO_WritePin(Green_GPIO_GPIO_Port, Green_GPIO_Pin, GPIO_PIN_SET);
          HAL_GPIO_WritePin(Red_GPIO_GPIO_Port, Red_GPIO_Pin, GPIO_PIN_RESET);
          red_led_state = 0;
          last_blink_time = HAL_GetTick();
        }
      }
    }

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
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief TIM3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM3_Init(void)
{

  /* USER CODE BEGIN TIM3_Init 0 */

  /* USER CODE END TIM3_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM3_Init 1 */

  /* USER CODE END TIM3_Init 1 */
  htim3.Instance = TIM3;
  htim3.Init.Prescaler = 0;
  htim3.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim3.Init.Period = 65535;
  htim3.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim3.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim3) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim3, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim3, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM3_Init 2 */

  /* USER CODE END TIM3_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, Green_GPIO_Pin|Red_GPIO_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : Green_GPIO_Pin Red_GPIO_Pin */
  GPIO_InitStruct.Pin = Green_GPIO_Pin|Red_GPIO_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : Input_Pin */
  GPIO_InitStruct.Pin = Input_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(Input_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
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
