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
#include "display.h"
#include "peripheral_init.h"
#include "as5600.h"
#include "robot_arm.h"
#include "sensors.h"
#include "stm32f4xx_hal.h"
#include "stm32f4xx_hal_def.h"
#include "stm32f4xx_hal_i2c.h"
#include <stdint.h>
#include <stdio.h>
#include <sys/reent.h>
#include "ssd1306.h"
#include "sts3215.h"
#include "tca9548a.h"
#include "tracking.h"
#include "robot_arm.h"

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
  Joint_t joints[JOINT_NUM] = {
    {.sensor_chn = 0, .servo_id = 1, .home_position = 2048},
    {.sensor_chn = 1, .servo_id = 2, .home_position = 2048},
    {.sensor_chn = 2, .servo_id = 3, .home_position = 2048}
  };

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
  UART2_Init();
  printf("UART Ready\r\n");
  fflush(stdout);

  I2C1_Init();
  as5600_init(&i2c1);
  HAL_StatusTypeDef mux_status = TCA9548A_Init();
  if(mux_status != HAL_OK){
    printf("TCA9548A init failed on I2C1 (HAL status %d)\r\n", (int)mux_status);
    fflush(stdout);
    Error_Handler();
  }
  printf("TCA9548A ready\r\n");
  fflush(stdout);
  UART1_Init();

  //servo connection check
  if(STS3215_Ping(3)){
    printf("id 3 success\r\n");
    fflush(stdout);
  }
  else{
    printf("failed\r\n");
    fflush(stdout);
  }


  // if(RobotArm_Init(joints)){
  //   printf("Robot arm initializded");
  // }

  //change id
  // if(STS3215_SetID(2, 3)){
  //   printf("changed\r\n");
  //   fflush(stdout);
  // }
  // else{
  //   printf("change failed\r\n");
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

  /* USER CODE END 2 */



  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  float joint_angle[JOINT_NUM] = {0};
  uint8_t valid[JOINT_NUM] = {0};
  while (1)
  {
    Sensors_Read(joint_angle, valid);

    uint16_t servo_position;

    SSD1306_Clear(); //Clear prev buffer

    //AS5600 angle
    if(AS5600_Raw_Angle(&angle) == HAL_OK){
      if(tracking_en){
        uint16_t target;

        if(Tracking_CalculateTarget(angle,
                                    master_inital,
                                    servo_inital,
                                    &target)){

            if(!STS3215_SetPosition(1, target)){
                tracking_en = false;
                printf("Servo command failed\r\n");
            }
        }
      }
    }
    Display_DrawAngle(10, 13, angle);

    //servo position
    if(STS3215_ReadPosition(1, &servo_position)){
      Display_DrawAngle(10, 35, servo_position);
    }

    HAL_StatusTypeDef status = SSD1306_Update();
    if(status != HAL_OK){
      printf("OLED Update Failed: %d\r\n", status);
    }

    HAL_Delay(20);


  }    
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */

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
