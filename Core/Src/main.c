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
#include "peripheral_init.h"
#include "as5600.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_i2c.h"
#include <stdint.h>
#include <stdio.h>
#include <sys/reent.h>
#include "ssd1306.h"
#include "sts3215.h"
#include "tca9548a.h"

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
static void MX_GPIO_Init(void);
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
  uint16_t angle;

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
  /* USER CODE BEGIN 2 */
  I2C1_Init();
  as5600_init(&i2c1);
  if(TCA9548A_Init() != HAL_OK){
    Error_Handler();
  }
  UART2_Init();
  printf("UART Ready\r\n");
  fflush(stdout);
  UART1_Init();

  //servo connection test
  if(STS3215_Ping(1)) {
    printf("success\r\n");
    fflush(stdout);
  }

  // //test as5600 through i2c mux
  // uint16_t test_angle[3] = {0};
  // for(uint8_t i = 0; i < 3; i++){
  //   if(TCA9548A_SelectChn(i) == HAL_OK){
  //       if(AS5600_Raw_Angle(&test_angle[i]) == HAL_OK){
  //         printf("encoder numer %u angle: %u\r\n", (unsigned)i, (unsigned)test_angle[i]);
  //     }
  //   }
  // }

  uint16_t master_inital;
  uint16_t servo_inital = 0;
  bool tracking_en = false;

  if(STS3215_SetTorque(1, false) &&
      AS5600_Raw_Angle(&master_inital) == HAL_OK &&
      STS3215_ReadPosition(1, &servo_inital) &&
      servo_inital <= 4095 &&
      ((servo_inital == 0 ? true : STS3215_SetPosition(1, 0))) &&
      STS3215_SetTorque(1, true)){
    tracking_en = true;
    servo_inital = 0;
    printf("Master Follower initialized\r\n");
  }
  else{
    printf("Initalization Falied\r\n");
  }



  I2C2_Init();
  HAL_StatusTypeDef oled_status = HAL_I2C_IsDeviceReady(&i2c2, 0x3C << 1, 3, 100);
  oled_status = SSD1306_Init(&i2c2);
  SSD1306_Clear();  //test clear function

  for(uint8_t x = 10; x < 60; x++){
    SSD1306_Draw(x, 20);
  }

  oled_status = SSD1306_Update();
  if(oled_status != HAL_OK){
    printf("Update Failed: %d\r\n", oled_status);
  }

  float joint_angle[3] = {0};
  uint8_t valid[3] = {0};

  /* USER CODE END 2 */



  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint16_t three_angle;

    for(uint8_t i = 0; i < 3; i++){
      valid[i] = 0;
      if(TCA9548A_SelectChn(i) == HAL_OK){
        if(HAL_I2C_IsDeviceReady(
          &i2c1, 
          TCA9584_ADDR, 
          3, 
          100) == HAL_OK){
            if(AS5600_Raw_Angle(&three_angle) == HAL_OK){
              joint_angle[i] = (float)three_angle * 360.0f / 4096.0f;
              valid[i] = 1;
            }
          }
      }
    }

    uint16_t servo_position;
    char angle_show[8];
    char servo_show[8];

    SSD1306_Clear(); //Clear prev buffer

    //AS5600 angle
    if(AS5600_Raw_Angle(&angle) == HAL_OK){
      if(tracking_en){
        int32_t delta = (int32_t)angle - master_inital;
        if(delta > 2048){
          delta -= 4096;
        }
        else if(delta < -2048){
          delta += 4096;
        }
        // if(delta > 114){
        //   delta = 114;
        // }
        // else if(delta < -114){
        //   delta = -114;
        // }

        int32_t target = (int32_t)servo_inital + delta;
        if(target >= 0 && target <= 4095){
          if(!STS3215_SetPosition(1, (uint16_t)target)){
            tracking_en = false;
            printf("Servo command failed\r\n");
          }
        }
      }
      uint32_t convert = (uint32_t)angle * 3600u / 4096u;
      snprintf(angle_show, sizeof(angle_show), "%lu.%lu", (unsigned long)(convert / 10u), 
              (unsigned long)(convert % 10u));
      
      SSD1306_DrawNum(10, 13, angle_show);
    }

    //servo position
    if(STS3215_ReadPosition(1, &servo_position)){
      uint32_t servo_convert = (uint32_t)servo_position * 3600u / 4096u;
      snprintf(servo_show, sizeof(servo_show), "%lu.%lu", (unsigned long)(servo_convert / 10u), 
              (unsigned long)(servo_convert % 10u));
      
      SSD1306_DrawNum(10, 35, servo_show);
    }

    HAL_StatusTypeDef status = SSD1306_Update();
    if(status != HAL_OK){
      printf("OLED Update Failed: %d\r\n", status);
    }

    HAL_Delay(20);


  }    
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
  }
  /* USER CODE END 3 */


/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = 16;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV4;
  RCC_OscInitStruct.PLL.PLLQ = 2;
  RCC_OscInitStruct.PLL.PLLR = 2;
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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : B1_Pin */
  GPIO_InitStruct.Pin = B1_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : USART_TX_Pin USART_RX_Pin */
  GPIO_InitStruct.Pin = USART_TX_Pin|USART_RX_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : LD2_Pin */
  GPIO_InitStruct.Pin = LD2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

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
