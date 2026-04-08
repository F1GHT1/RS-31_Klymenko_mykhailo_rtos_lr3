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
UART_HandleTypeDef huart6;

/* USER CODE BEGIN PV */
typedef enum {
    STATE_IDLE,           // Стан очікування паузи 2 сек
    STATE_SENDING,        // Стан відправки наступного символу
    STATE_MORSE_DISPLAY   // Стан отримання байта та його відображення світлодіодом
} SystemState;

SystemState currentState = STATE_IDLE; // Початковий стан

char message[] = "Test3"; // Рядок для передачі
int charIdx = 0;          // Індекс поточного символу в рядку
uint32_t lastExecution = 0; // Змінна для відліку часу без блокування процесора
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART6_UART_Init(void);
/* USER CODE BEGIN PFP */
void Morse_Flash(int duration);
void Process_Morse(char c);
char CMSIS_ReceiveChar(USART_TypeDef* USARTx);
void CMSIS_SendChar(USART_TypeDef* USARTx, char c);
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
  MX_USART6_UART_Init();
  /* USER CODE BEGIN 2 */

  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  switch (currentState) {
	          case STATE_IDLE:
	              // Реалізація "реального часу": перевіряємо, чи пройшло 2000 мс
	              // HAL_GetTick() повертає кількість мілісекунд з моменту старту
	              if (HAL_GetTick() - lastExecution >= 2000) {
	                  charIdx = 0; // Скидаємо індекс повідомлення
	                  currentState = STATE_SENDING; // Переходимо до відправки
	              }
	              break;

	          case STATE_SENDING:
	              // Перевіряємо, чи ми не дійшли до кінця рядка
	              if (message[charIdx] != '\0') {
	                  // Викликаємо функцію передачі через регістри
	                  CMSIS_SendChar(USART6, message[charIdx]);
	                  // Після відправки чекаємо на прийом цього ж символу
	                  currentState = STATE_MORSE_DISPLAY;
	              } else {
	                  // Повідомлення закінчилось, фіксуємо час і йдемо в режим очікування
	                  lastExecution = HAL_GetTick();
	                  currentState = STATE_IDLE;
	              }
	              break;

	          case STATE_MORSE_DISPLAY: {
	              // Отримуємо байт з USART1 (куди він прийшов по дроту з USART6)
	              // Використовуємо CMSIS для прямого доступу до регістрів
	              char rxData = CMSIS_ReceiveChar(USART1);

	              // Відображаємо символ через світлодіод
	              Process_Morse(rxData);

	              charIdx++; // Переходимо до наступного символу
	              currentState = STATE_SENDING; // Повертаємось до відправки
	              break;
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

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 12;
  RCC_OscInitStruct.PLL.PLLN = 96;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 4;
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

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_3) != HAL_OK)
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
  * @brief USART6 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART6_UART_Init(void)
{

  /* USER CODE BEGIN USART6_Init 0 */

  /* USER CODE END USART6_Init 0 */

  /* USER CODE BEGIN USART6_Init 1 */

  /* USER CODE END USART6_Init 1 */
  huart6.Instance = USART6;
  huart6.Init.BaudRate = 9600;
  huart6.Init.WordLength = UART_WORDLENGTH_8B;
  huart6.Init.StopBits = UART_STOPBITS_1;
  huart6.Init.Parity = UART_PARITY_NONE;
  huart6.Init.Mode = UART_MODE_TX_RX;
  huart6.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart6.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart6) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART6_Init 2 */

  /* USER CODE END USART6_Init 2 */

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
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(USER_LED_GPIO_Port, USER_LED_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin : USER_LED_Pin */
  GPIO_InitStruct.Pin = USER_LED_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(USER_LED_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
// Відправка символу через регістр DR (CMSIS)
/**
 * @brief Відправка байта через USART (CMSIS)
 * @param USARTx: Вказівник на структуру регістрів USART (напр. USART6)
 * @param c: Символ для передачі
 */
void CMSIS_SendChar(USART_TypeDef* USARTx, char c) {
    // SR (Status Register) містить прапори стану
    // TXE (Transmit Data Register Empty) стає 1, коли регістр DR порожній
    while (!(USARTx->SR & USART_SR_TXE));

    // DR (Data Register) - запис у цей регістр ініціює передачу даних
    USARTx->DR = c;
}

/**
 * @brief Прийом байта через USART (CMSIS)
 * @param USARTx: Вказівник на структуру регістрів USART (напр. USART1)
 * @retval Отриманий символ
 */
char CMSIS_ReceiveChar(USART_TypeDef* USARTx) {
    // RXNE (Read Data Register Not Empty) стає 1, коли в DR з'явився новий байт
    while (!(USARTx->SR & USART_SR_RXNE));

    // Читання з регістру DR автоматично скидає прапор RXNE
    return (char)USARTx->DR;
}

/**
 * @brief Функція керування світлодіодом (Азбука Морзе)
 * @param duration: тривалість сигналу (200 - крапка, 600 - тире)
 */
void Morse_Flash(int duration) {
    // На платі Black Pill LED (PC13) підключений катодом до піна
    // GPIO_PIN_RESET (0V) -> світлодіод вмикається
    HAL_GPIO_WritePin(USER_LED_GPIO_Port, USER_LED_Pin, GPIO_PIN_RESET);
    HAL_Delay(duration);

    // GPIO_PIN_SET (3.3V) -> світлодіод вимикається
    HAL_GPIO_WritePin(USER_LED_GPIO_Port, USER_LED_Pin, GPIO_PIN_SET);
    HAL_Delay(200); // Обов'язкова пауза між елементами однієї букви
}

/**
 * @brief Розкодування символу в сигнали Морзе
 */
void Process_Morse(char c) {
    // Аналізуємо прийнятий символ
    switch (c) {
        case 'T': case 't':
            Morse_Flash(600); // Тире
            break;
        case 'e':
            Morse_Flash(200); // Крапка
            break;
        case 's':
            Morse_Flash(200); Morse_Flash(200); Morse_Flash(200); // Три крапки
            break;
        case '3':
            Morse_Flash(200); Morse_Flash(200); Morse_Flash(200); // Крапка, крапка, крапка
            Morse_Flash(600); Morse_Flash(600);                   // Тире, тире
            break;
    }
    HAL_Delay(400); // Пауза між різними буквами повідомлення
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
