/**
 * main.c - Clock tree and peripheral set-up for the STM32F407G-DISC1, then the
 * FreeRTOS application (App/). Hand-written HAL code, no CubeMX generation
 * needed. Pin and timer map: App/Inc/board.h (report "Pin and peripheral assignment").
 *
 * Clocks: HSE 8 MHz -> PLL (M=8, N=336, P=2, Q=7) -> SYSCLK 168 MHz, 48 MHz for RNG.
 *         AHB 168 MHz, APB1 42 MHz (timers 84 MHz), APB2 84 MHz.
 */
#include "main.h"
#include "app.h"

CAN_HandleTypeDef  hcan1, hcan2;
CRC_HandleTypeDef  hcrc;
I2C_HandleTypeDef  hi2c1;
DMA_HandleTypeDef  hdma_i2c1_tx, hdma_usart2_tx;
RNG_HandleTypeDef  hrng;
TIM_HandleTypeDef  htim2, htim3, htim5, htim7;
UART_HandleTypeDef huart2;

static void SystemClock_Config(void);
static void GPIO_Init(void);
static void DMA_Init(void);
static void TIM_Init(void);
static void I2C1_Init(void);
static void USART2_Init(void);
static void CAN_Init(void);

int main(void)
{
  HAL_Init();
  SystemClock_Config();

  /* DWT cycle counter for microsecond delays */
  DCB->DEMCR |= DCB_DEMCR_TRCENA_Msk;
  DWT->CYCCNT = 0;
  DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

  GPIO_Init();
  DMA_Init();
  TIM_Init();
  I2C1_Init();
  USART2_Init();
  CAN_Init();

  hcrc.Instance = CRC;
  if (HAL_CRC_Init(&hcrc) != HAL_OK) Error_Handler();
  hrng.Instance = RNG;
  if (HAL_RNG_Init(&hrng) != HAL_OK) Error_Handler();

  app_start();   /* never returns */
  for (;;) { }
}

static void SystemClock_Config(void)
{
  RCC_OscInitTypeDef o = {0};
  RCC_ClkInitTypeDef c = {0};
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);
  o.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  o.HSEState = RCC_HSE_ON;
  o.PLL.PLLState = RCC_PLL_ON;
  o.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  o.PLL.PLLM = 8;
  o.PLL.PLLN = 336;
  o.PLL.PLLP = RCC_PLLP_DIV2;
  o.PLL.PLLQ = 7;
  if (HAL_RCC_OscConfig(&o) != HAL_OK) Error_Handler();
  c.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  c.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  c.AHBCLKDivider = RCC_SYSCLK_DIV1;
  c.APB1CLKDivider = RCC_HCLK_DIV4;
  c.APB2CLKDivider = RCC_HCLK_DIV2;
  if (HAL_RCC_ClockConfig(&c, FLASH_LATENCY_5) != HAL_OK) Error_Handler();
}

static void GPIO_Init(void)
{
  GPIO_InitTypeDef g = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();
  __HAL_RCC_GPIOE_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();

  /* triggers (zones + interferers) and buzzer: push-pull outputs, low */
  HAL_GPIO_WritePin(GPIOE, TRIG_ALL_PINS | INTF_A_PIN | INTF_B_PIN | BUZ_PIN, GPIO_PIN_RESET);
  g.Pin = TRIG_ALL_PINS | INTF_A_PIN | INTF_B_PIN | BUZ_PIN;
  g.Mode = GPIO_MODE_OUTPUT_PP;
  g.Pull = GPIO_NOPULL;
  g.Speed = GPIO_SPEED_FREQ_MEDIUM;
  HAL_GPIO_Init(GPIOE, &g);

  /* 1-Wire: open drain, released (external 4.7k pull-up) */
  HAL_GPIO_WritePin(OW_PORT, OW_PIN, GPIO_PIN_SET);
  g.Pin = OW_PIN;
  g.Mode = GPIO_MODE_OUTPUT_OD;
  g.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(OW_PORT, &g);

  /* on-board LEDs */
  HAL_GPIO_WritePin(LED_PORT, LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE, GPIO_PIN_RESET);
  g.Pin = LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE;
  g.Mode = GPIO_MODE_OUTPUT_PP;
  g.Pull = GPIO_NOPULL;
  g.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_PORT, &g);

  /* user button (board has an external pull-down) */
  g.Pin = BTN_PIN;
  g.Mode = GPIO_MODE_INPUT;
  g.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BTN_PORT, &g);
}

static void DMA_Init(void)
{
  __HAL_RCC_DMA1_CLK_ENABLE();
  HAL_NVIC_SetPriority(DMA1_Stream6_IRQn, 8, 0);   /* USART2 TX */
  HAL_NVIC_EnableIRQ(DMA1_Stream6_IRQn);
  HAL_NVIC_SetPriority(DMA1_Stream7_IRQn, 8, 0);   /* I2C1 TX */
  HAL_NVIC_EnableIRQ(DMA1_Stream7_IRQn);
}

static void ic_timer(TIM_HandleTypeDef *h, TIM_TypeDef *inst, uint32_t period, int nch)
{
  TIM_IC_InitTypeDef ic = {0};
  h->Instance = inst;
  h->Init.Prescaler = 84 - 1;                 /* 84 MHz / 84 = 1 MHz, 1 us per count */
  h->Init.CounterMode = TIM_COUNTERMODE_UP;
  h->Init.Period = period;
  h->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  h->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_IC_Init(h) != HAL_OK) Error_Handler();
  ic.ICPolarity = TIM_INPUTCHANNELPOLARITY_BOTHEDGE;
  ic.ICSelection = TIM_ICSELECTION_DIRECTTI;
  ic.ICPrescaler = TIM_ICPSC_DIV1;
  ic.ICFilter = 0x3;                          /* light glitch filter */
  static const uint32_t ch[4] = { TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4 };
  for (int i = 0; i < nch; i++) {
    if (HAL_TIM_IC_ConfigChannel(h, &ic, ch[i]) != HAL_OK) Error_Handler();
    if (HAL_TIM_IC_Start_IT(h, ch[i]) != HAL_OK) Error_Handler();
  }
}

static void TIM_Init(void)
{
  /* TIM5: 32-bit free-running 1 MHz timebase + compare channel 1 for the scheduler */
  htim5.Instance = TIM5;
  htim5.Init.Prescaler = 84 - 1;
  htim5.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim5.Init.Period = 0xFFFFFFFFu;
  htim5.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim5.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim5) != HAL_OK) Error_Handler();
  if (HAL_TIM_Base_Start(&htim5) != HAL_OK) Error_Handler();

  /* TIM3 (16 bit) CH1..4 = RL, RCL, RCR, RR; TIM2 (32 bit) CH1..2 = FL, FR */
  ic_timer(&htim3, TIM3, 0xFFFFu, 4);
  ic_timer(&htim2, TIM2, 0xFFFFFFFFu, 2);

  /* TIM7: interferer period, 100 kHz count (10 us) */
  htim7.Instance = TIM7;
  htim7.Init.Prescaler = 840 - 1;
  htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim7.Init.Period = 5500 - 1;
  htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim7) != HAL_OK) Error_Handler();
}

static void I2C1_Init(void)
{
  hi2c1.Instance = I2C1;
  hi2c1.Init.ClockSpeed = 400000;
  hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK) Error_Handler();
}

static void USART2_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  if (HAL_UART_Init(&huart2) != HAL_OK) Error_Handler();
}

static void can_one(CAN_HandleTypeDef *h, CAN_TypeDef *inst)
{
  /* 500 kbit/s: APB1 42 MHz / 6 = 7 MHz, 1 + 11 + 2 = 14 tq, sample point 85.7 % */
  h->Instance = inst;
  h->Init.Prescaler = 6;
  h->Init.Mode = CAN_MODE_NORMAL;
  h->Init.SyncJumpWidth = CAN_SJW_1TQ;
  h->Init.TimeSeg1 = CAN_BS1_11TQ;
  h->Init.TimeSeg2 = CAN_BS2_2TQ;
  h->Init.TimeTriggeredMode = DISABLE;
  h->Init.AutoBusOff = ENABLE;
  h->Init.AutoWakeUp = DISABLE;
  h->Init.AutoRetransmission = ENABLE;
  h->Init.ReceiveFifoLocked = DISABLE;
  h->Init.TransmitFifoPriority = ENABLE;
  if (HAL_CAN_Init(h) != HAL_OK) Error_Handler();
}

static void CAN_Init(void)
{
  can_one(&hcan1, CAN1);
  can_one(&hcan2, CAN2);
}

void Error_Handler(void)
{
  __disable_irq();
  /* all LEDs on = fatal init error */
  LED_PORT->BSRR = LED_GREEN | LED_ORANGE | LED_RED | LED_BLUE;
  for (;;) { }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line) { (void)file; (void)line; Error_Handler(); }
#endif
