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
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <string.h>
#include "receive.h"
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

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */
void Motor_SetSpeed(uint8_t speed, uint8_t direction);
void Servo_SetAngle(uint16_t angle);

/* 通用两段线性映射：以中位为基准，把输入 [in_min, in_max] 映射到输出 [out_min, out_max]，
   中位 in_mid 对应输出中值 (out_min+out_max)/2 */
uint16_t Map_Range(uint16_t input, uint16_t in_min, uint16_t in_mid, uint16_t in_max,
                   uint16_t out_min, uint16_t out_max);

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
uint8_t uart1_rx_byte;
uint8_t uart2_rx_byte;  
char crsf_log[160];
static uint8_t unlocked = 0; // 0=锁定，1=解锁
int angle_offset = 3; // 舵机角度偏移量，单位：度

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
  MX_TIM2_Init();
  MX_TIM3_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  HAL_TIM_PWM_Start(&htim2, TIM_CHANNEL_1);
  HAL_TIM_PWM_Start(&htim3, TIM_CHANNEL_1);
  HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1);
  HAL_UART_Receive_IT(&huart2, &uart2_rx_byte, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    if (CRSF_ParseFrame())
    {
      /* 解析到新帧，打印全部 16 个通道值 */
      // sprintf(crsf_log, "CH1:%04u CH2:%04u CH3:%04u CH4:%04u "
      //                   "CH5:%04u CH6:%04u CH7:%04u CH8:%04u "
      //                   "CH9:%04u CH10:%04u CH11:%04u CH12:%04u "
      //                   "CH13:%04u CH14:%04u CH15:%04u CH16:%04u\r\n",
      //         CRSF_Ch[0], CRSF_Ch[1], CRSF_Ch[2], CRSF_Ch[3],
      //         CRSF_Ch[4], CRSF_Ch[5], CRSF_Ch[6], CRSF_Ch[7],
      //         CRSF_Ch[8], CRSF_Ch[9], CRSF_Ch[10], CRSF_Ch[11],
      //         CRSF_Ch[12], CRSF_Ch[13], CRSF_Ch[14], CRSF_Ch[15]);
      // HAL_UART_Transmit(&huart2, (uint8_t *)crsf_log, strlen(crsf_log), HAL_MAX_DELAY);

      uint8_t speed = (uint8_t)Map_Range(CRSF_Ch[2], 174u, 992u, 1810u, 0u, 100u);
      uint8_t direction = (CRSF_Ch[7] < 992u) ? 0 : 1; // CH4 < 992u 为前进，>= 992u 为后退
      uint8_t angle = (uint8_t)Map_Range(CRSF_Ch[0], 182u, 992u, 1808u, 0u, 180u);

      // sprintf(crsf_log, "CH1:%04u\r\n", n);
      // HAL_UART_Transmit(&huart2, (uint8_t *)crsf_log, strlen(crsf_log), HAL_MAX_DELAY);
      if (CRSF_Ch[4] < 992u) // CH6 低档 = 上锁
      {
        unlocked = 0;
        Motor_SetSpeed(0, 0);
      }
      else if (CRSF_Ch[4] > 992u) // CH6 高档 = 解锁
      {
        /* 只有油门为 0 时才允许从“锁定”变“解锁” */
        if (!unlocked && speed == 0)
        {
          unlocked = 1;
        }
        /* 已解锁状态保持，不因 speed>0 而锁上 */
      }
      Servo_SetAngle(angle+angle_offset);
      if (unlocked)
      {
        uint8_t speed = (uint8_t)Map_Range(CRSF_Ch[2], 174u, 992u, 1810u, 0u, 100u);
        Motor_SetSpeed(speed, direction);
      }
      else
      {
        Motor_SetSpeed(0, 0);
      }
    }
    // __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, 1500);
    // // n+=1;
    // Servo_SetAngle(180);
    // Motor_SetSpeed(15, 0);
    // HAL_Delay(1000);
    // Motor_SetSpeed(0, 0);
    // HAL_Delay(1000);
    // HAL_UART_Transmit(&huart2, (uint8_t *)"Hello, World!\r\n", 15, HAL_MAX_DELAY);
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
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void Motor_SetSpeed(uint8_t speed, uint8_t direction)
{
  if (direction == 0) // Forward
  {
    HAL_GPIO_WritePin(PH1_GPIO_Port, PH1_Pin, GPIO_PIN_SET);
  }
  else // Backward
  {
    HAL_GPIO_WritePin(PH1_GPIO_Port, PH1_Pin, GPIO_PIN_RESET);
  }

  __HAL_TIM_SetCompare(&htim2, TIM_CHANNEL_1, speed);
}

void Servo_SetAngle(uint16_t angle)
{
  uint16_t pulse_width = 1000 + (((180-angle) * 1000) / 180);
  __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, pulse_width);
}

/**
 * @brief 通用两段线性映射：以中位为基准
 * @param input   待映射值
 * @param in_min  输入下限
 * @param in_mid  输入中位（对应输出中值）
 * @param in_max  输入上限
 * @param out_min 输出下限
 * @param out_max 输出上限
 * @return 映射后的值（钳位在 [out_min, out_max]）
 */
uint16_t Map_Range(uint16_t input, uint16_t in_min, uint16_t in_mid, uint16_t in_max,
                   uint16_t out_min, uint16_t out_max)
{
  uint32_t out_mid = ((uint32_t)out_min + out_max) / 2u; /* 输出中值 */

  /* 低于中位：由 [in_min, in_mid] 映射到 [out_min, out_mid] */
  if (input <= in_mid)
  {
    if (input <= in_min)
      return out_min;
    return (uint16_t)(out_min + (uint32_t)(input - in_min) * (out_mid - out_min) / (uint32_t)(in_mid - in_min));
  }
  /* 高于中位：由 [in_mid, in_max] 映射到 [out_mid, out_max] */
  else
  {
    if (input >= in_max)
      return out_max;
    return (uint16_t)(out_mid + (uint32_t)(input - in_mid) * (out_max - out_mid) / (uint32_t)(in_max - in_mid));
  }
}

void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
  if (huart->Instance == USART1)
  {
    HAL_UART_Receive_IT(&huart1, &uart1_rx_byte, 1);
    CRSF_ReceiveByte(uart1_rx_byte);
  }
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
