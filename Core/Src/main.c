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
#include "adc.h"
#include "usart.h"
#include "tim.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "FOC_Math.h"
#include "SVPWM.h"
#include "BSP_PWM.h"
#include "BSP_UART.h"
#include "BSP_Encoder.h"
#include "BSP_ADC.h"
#include "FOC_Core.h"
#include "PID.h"
#include "FOC_Calib.h"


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
FOC_Handle_TypeDef  FOC_Data;
SVPWM_Handle_TypeDef SVPWM_Data;
Encoder_Handle motor_encoder; // 定义一个编码器实例
CurrentSense_t MotorCurrent; // 实例化

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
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
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_LPUART1_UART_Init();
  MX_TIM1_Init();
  MX_TIM3_Init();
  MX_ADC1_Init();
  MX_ADC2_Init();
  /* USER CODE BEGIN 2 */
// ========================================================
  // 1. 初始化算法与参数
  // ========================================================
  SVPWM_Init(&SVPWM_Data, 24.0f, 4250.0f);
  BSP_Encoder_Init(&motor_encoder, &htim3, 5); 
	MotorCmd_Init(&MotorCmd);
  
  PI_Init(&PI_Id, 0.31128f, 0.0158f, 24.0f/sqrt(3.0f)*0.9f); 
  PI_Init(&PI_Iq, 0.31128f, 0.0158f, 24.0f/sqrt(3.0f)*0.9f); 
	
	// 速度环的输出是“电流(安培)”， Max_Out 是极限电流
	// 防止速度误差过大时直接烧管子
	PI_Init(&PI_Speed, 0.005f, 0.00005f, 5.0f); 

  // ========================================================
  // 2. 开启定时器脉冲 (必须先开 PWM，给 ADC 提供硬件触发)
  // ========================================================
  PWM_Set_Duty(2125, 2125, 2125); 
  PWM_Start_Output(); 

  // ========================================================
  // 3. ADC 零点校准 
  // ========================================================
  BSP_ADC_Init(&MotorCurrent, &hadc1, &hadc2);
  BSP_ADC_Calibrate(&MotorCurrent); 

  // ========================================================
  // 4. 执行静态标定 
  // ========================================================
  float true_offset = FOC_Calibrate_Encoder_Offset(2.0f, 1000); // 
  motor_encoder.offset_elec_angle = true_offset; 

  // ========================================================
  // 5. 开启中断
  // ========================================================
  HAL_ADCEx_InjectedStart(&hadc2);
  HAL_ADCEx_InjectedStart_IT(&hadc1);


  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
		// 使能电机
			MotorCmd.Motor_Enable = 1;
		// 设置转速
      MotorCmd.Target_Speed = 500.0f;
			
		// 每 10ms 获取一次母线电压，供中断里的防御机制使用
      static uint8_t vbus_tick = 0;
      if (++vbus_tick >= 10) { 
          vbus_tick = 0;
          BSP_ADC_Get_Vbus(&MotorCurrent); 
      }


		static uint8_t print_tick = 0;
    if(print_tick++ >= 20) { 
        print_tick = 0;
				//printf("%.2f,%.2f,%.2f\n",  MotorCurrent.Ia,MotorCurrent.Ib,MotorCurrent.Ic);
        //printf("%.2f\n",  motor_encoder.elec_angle);
				printf("%.2f,%.2f\n",FOC_Data.Id,FOC_Data.Iq);
				//printf("%.2f\n",motor_encoder.speed_rpm_filtered);
				//printf("Vbus:%.2f\n", MotorCurrent.Vbus);
    }
		// 5. 锁定节拍 (确保 BSP_Encoder_Update 的 dt 参数准确)
		HAL_Delay(1);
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

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1_BOOST);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV6;
  RCC_OscInitStruct.PLL.PLLN = 85;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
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
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */
void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *hadc) {
    if(hadc->Instance == ADC1) {
        // 调用模块函数
        BSP_ADC_Process_Callback(&MotorCurrent);
     
        // FOC 核心运算
				FOC_Core_ISR();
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
