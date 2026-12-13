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
#include "modbus.h"
#include "sim800.h"
#include <string.h>
#include <stdio.h>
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
UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
volatile uint16_t g_temperature = 0;
volatile uint16_t g_voltage_raw = 0;
volatile uint16_t g_device_status = 0;

volatile uint8_t g_modbus_status = 0;

char sim800_response[128];
SIM800_Status sim800_status;

uint8_t sim800_ready = 0;

#define SIM800_APN       "YOUR_APN" // بعدا باید با apn اپراتور سیم کارت جایگزین بشه
#define MQTT_SERVER      "test.mosquitto.org:1883"
#define MQTT_CLIENT_ID   "stm32-device001"
#define MQTT_TOPIC       "interview-demo/device001/telemetry"

uint8_t mqtt_connected = 0;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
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
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */
  /* 1. Check AT communication */
  sim800_status = SIM800_SendCommand(
      &huart1, "AT", "OK",
      sim800_response, sizeof(sim800_response), 2000
  );

  /* 2. Check SIM card */
  if (sim800_status == SIM800_OK)
  {
      sim800_status = SIM800_SendCommand(
          &huart1, "AT+CPIN?", "+CPIN: READY",
          sim800_response, sizeof(sim800_response), 3000
      );
  }

  /* 3. Check network registration */
  if (sim800_status == SIM800_OK)
  {
      sim800_status = SIM800_SendCommand(
          &huart1, "AT+CREG?", "+CREG:",
          sim800_response, sizeof(sim800_response), 3000
      );

      if (sim800_status == SIM800_OK)
      {
          if (strstr(sim800_response, ",1") == NULL &&
              strstr(sim800_response, ",5") == NULL)
          {
              sim800_status = SIM800_ERROR;
          }
      }
  }

  /* 4. Check GPRS attachment */
  if (sim800_status == SIM800_OK)
  {
      sim800_status = SIM800_SendCommand(
          &huart1, "AT+CGATT?", "+CGATT: 1",
          sim800_response, sizeof(sim800_response), 5000
      );
  }

  /* All checks passed */
  if (sim800_status == SIM800_OK)
  {
      sim800_ready = 1;
  }

  //------- MQTT

  if (sim800_ready)
  {
      sim800_status = SIM800_SendCommand(
          &huart1,
          "AT+SAPBR=3,1,\"Contype\",\"GPRS\"",
          "OK", sim800_response, sizeof(sim800_response), 5000
      );

      if (sim800_status == SIM800_OK)
      {
          sim800_status = SIM800_SendCommand(
              &huart1,
              "AT+SAPBR=3,1,\"APN\",\"" SIM800_APN "\"",
              "OK", sim800_response, sizeof(sim800_response), 5000
          );
      }

      if (sim800_status == SIM800_OK)
      {
          sim800_status = SIM800_SendCommand(
              &huart1,
              "AT+SAPBR=1,1",
              "OK", sim800_response, sizeof(sim800_response), 15000
          );
      }

      if (sim800_status == SIM800_OK)
      {
          sim800_status = SIM800_SendCommand(
              &huart1,
              "AT+SAPBR=2,1",
              "+SAPBR: 1,1,",
              sim800_response, sizeof(sim800_response), 5000
          );
      }

      if (sim800_status == SIM800_OK)
      {
          sim800_status = SIM800_SendCommand(
              &huart1,
              "AT+SMCONF=\"CID\",1",
              "OK", sim800_response, sizeof(sim800_response), 5000
          );
      }

      if (sim800_status == SIM800_OK)
      {
          sim800_status = SIM800_SendCommand(
              &huart1,
              "AT+SMCONF=\"URL\",\"" MQTT_SERVER "\"",
              "OK", sim800_response, sizeof(sim800_response), 5000
          );
      }

      if (sim800_status == SIM800_OK)
      {
          sim800_status = SIM800_SendCommand(
              &huart1,
              "AT+SMCONF=\"CLIENTID\",\"" MQTT_CLIENT_ID "\"",
              "OK", sim800_response, sizeof(sim800_response), 5000
          );
      }

      if (sim800_status == SIM800_OK)
      {
          sim800_status = SIM800_SendCommand(
              &huart1,
              "AT+SMCONF=\"CLEANSS\",1",
              "OK", sim800_response, sizeof(sim800_response), 5000
          );
      }

      if (sim800_status == SIM800_OK)
      {
          sim800_status = SIM800_SendCommand(
              &huart1,
              "AT+SMCONN",
              "OK", sim800_response, sizeof(sim800_response), 30000
          );
      }

      if (sim800_status == SIM800_OK)
      {
          mqtt_connected = 1;
      }
  }

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	  uint8_t request[8];
	  uint8_t response[11];

	  uint16_t registers[3];
	  uint8_t exception_code = 0;

	  uint8_t request_length;
	  uint8_t response_length = 0;
	  uint8_t remaining_length;

	  request_length = Modbus_BuildReadRequest(
	      1,
	      0,
	      3,
	      request
	  );

	  if (request_length == 8)
	  {
	      if (HAL_UART_Transmit(
	              &huart2,
	              request,
	              request_length,
	              1000
	          ) == HAL_OK)
	      {
	          if (HAL_UART_Receive(
	                  &huart2,
	                  response,
	                  3,
	                  1000
	              ) == HAL_OK)
	          {
	              if (response[1] == 0x83)
	              {
	                  remaining_length = 2;
	              }
	              else if (response[1] == 0x03 &&
	                       response[2] <= 6)
	              {
	                  remaining_length = response[2] + 2;
	              }
	              else
	              {
	                  remaining_length = 0;
	              }

	              if (remaining_length > 0 &&
	                  HAL_UART_Receive(
	                      &huart2,
	                      &response[3],
	                      remaining_length,
	                      1000
	                  ) == HAL_OK)
	              {
	                  response_length = 3 + remaining_length;

	                  g_modbus_status = Modbus_ParseReadResponse(
	                      1,
	                      3,
	                      response,
	                      response_length,
	                      registers,
	                      &exception_code
	                  );

	                  if (g_modbus_status == MODBUS_OK)
	                  {
	                      g_temperature = registers[0];
	                      g_voltage_raw = registers[1];
	                      g_device_status = registers[2];

	                      if (mqtt_connected)
	                      {
	                          char payload[128];
	                          char publish_command[256];

	                          snprintf(
	                              payload,
	                              sizeof(payload),
	                              "temperature=%u,voltage=%u.%u,status=%u",
	                              (unsigned int)g_temperature,
	                              (unsigned int)(g_voltage_raw / 10),
	                              (unsigned int)(g_voltage_raw % 10),
	                              (unsigned int)g_device_status
	                          );

	                          snprintf(
	                              publish_command,
	                              sizeof(publish_command),
	                              "AT+SMPUB=\"%s\",1,0,\"%s\"",
	                              MQTT_TOPIC,
	                              payload
	                          );

	                          sim800_status = SIM800_SendCommand(
	                              &huart1,
	                              publish_command,
	                              "+SMPUB:",
	                              sim800_response,
	                              sizeof(sim800_response),
	                              10000
	                          );
	                      }
	                  }
	              }
	          }
	      }
	  }

	  HAL_Delay(1000);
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
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 9600;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 9600;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOA_CLK_ENABLE();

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
