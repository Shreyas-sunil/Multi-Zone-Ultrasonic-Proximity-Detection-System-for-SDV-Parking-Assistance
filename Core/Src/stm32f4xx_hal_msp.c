/**
 * stm32f4xx_hal_msp.c - Pin, clock, DMA and NVIC set-up for each peripheral.
 * Interrupt priorities: timers 5 (highest that may call FreeRTOS), CAN 7,
 * UART/I2C/DMA 8, SysTick/PendSV 15.
 */
#include "main.h"
#include "app.h"

extern DMA_HandleTypeDef hdma_i2c1_tx, hdma_usart2_tx;

void HAL_MspInit(void)
{
  __HAL_RCC_SYSCFG_CLK_ENABLE();
  __HAL_RCC_PWR_CLK_ENABLE();
  HAL_NVIC_SetPriorityGrouping(NVIC_PRIORITYGROUP_4);
}

static void af_pin(GPIO_TypeDef *port, uint32_t pins, uint32_t af, uint32_t pull, uint32_t mode)
{
  GPIO_InitTypeDef g = {0};
  g.Pin = pins; g.Mode = mode; g.Pull = pull; g.Speed = GPIO_SPEED_FREQ_VERY_HIGH; g.Alternate = af;
  HAL_GPIO_Init(port, &g);
}

void HAL_TIM_IC_MspInit(TIM_HandleTypeDef *h)
{
  if (h->Instance == TIM3) {
    __HAL_RCC_TIM3_CLK_ENABLE();
    /* PB4 CH1, PB5 CH2, PB0 CH3, PB1 CH4 (AF2); pull-down keeps a loose echo wire low */
    af_pin(GPIOB, GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_0 | GPIO_PIN_1, GPIO_AF2_TIM3, GPIO_PULLDOWN, GPIO_MODE_AF_PP);
    HAL_NVIC_SetPriority(TIM3_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(TIM3_IRQn);
  } else if (h->Instance == TIM2) {
    __HAL_RCC_TIM2_CLK_ENABLE();
    /* PA15 CH1, PB3 CH2 (AF1). These are JTAG pins: debug with SWD only. */
    af_pin(GPIOA, GPIO_PIN_15, GPIO_AF1_TIM2, GPIO_PULLDOWN, GPIO_MODE_AF_PP);
    af_pin(GPIOB, GPIO_PIN_3, GPIO_AF1_TIM2, GPIO_PULLDOWN, GPIO_MODE_AF_PP);
    HAL_NVIC_SetPriority(TIM2_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(TIM2_IRQn);
  }
}

void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *h)
{
  if (h->Instance == TIM5) {
    __HAL_RCC_TIM5_CLK_ENABLE();
    HAL_NVIC_SetPriority(TIM5_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(TIM5_IRQn);
  } else if (h->Instance == TIM7) {
    __HAL_RCC_TIM7_CLK_ENABLE();
    HAL_NVIC_SetPriority(TIM7_IRQn, 5, 0);
    HAL_NVIC_EnableIRQ(TIM7_IRQn);
  }
}

void HAL_I2C_MspInit(I2C_HandleTypeDef *h)
{
  if (h->Instance != I2C1) return;
  /* PB6 SCL, PB9 SDA (shared with the on-board CS43L22, which uses address 0x94) */
  af_pin(GPIOB, GPIO_PIN_6 | GPIO_PIN_9, GPIO_AF4_I2C1, GPIO_PULLUP, GPIO_MODE_AF_OD);
  __HAL_RCC_I2C1_CLK_ENABLE();

  hdma_i2c1_tx.Instance = DMA1_Stream7;
  hdma_i2c1_tx.Init.Channel = DMA_CHANNEL_1;
  hdma_i2c1_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
  hdma_i2c1_tx.Init.PeriphInc = DMA_PINC_DISABLE;
  hdma_i2c1_tx.Init.MemInc = DMA_MINC_ENABLE;
  hdma_i2c1_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
  hdma_i2c1_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  hdma_i2c1_tx.Init.Mode = DMA_NORMAL;
  hdma_i2c1_tx.Init.Priority = DMA_PRIORITY_LOW;
  hdma_i2c1_tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
  if (HAL_DMA_Init(&hdma_i2c1_tx) != HAL_OK) Error_Handler();
  __HAL_LINKDMA(h, hdmatx, hdma_i2c1_tx);

  HAL_NVIC_SetPriority(I2C1_EV_IRQn, 8, 0);
  HAL_NVIC_EnableIRQ(I2C1_EV_IRQn);
  HAL_NVIC_SetPriority(I2C1_ER_IRQn, 8, 0);
  HAL_NVIC_EnableIRQ(I2C1_ER_IRQn);
}

void HAL_UART_MspInit(UART_HandleTypeDef *h)
{
  if (h->Instance != USART2) return;
  __HAL_RCC_USART2_CLK_ENABLE();
  af_pin(GPIOA, GPIO_PIN_2 | GPIO_PIN_3, GPIO_AF7_USART2, GPIO_PULLUP, GPIO_MODE_AF_PP);

  hdma_usart2_tx.Instance = DMA1_Stream6;
  hdma_usart2_tx.Init.Channel = DMA_CHANNEL_4;
  hdma_usart2_tx.Init.Direction = DMA_MEMORY_TO_PERIPH;
  hdma_usart2_tx.Init.PeriphInc = DMA_PINC_DISABLE;
  hdma_usart2_tx.Init.MemInc = DMA_MINC_ENABLE;
  hdma_usart2_tx.Init.PeriphDataAlignment = DMA_PDATAALIGN_BYTE;
  hdma_usart2_tx.Init.MemDataAlignment = DMA_MDATAALIGN_BYTE;
  hdma_usart2_tx.Init.Mode = DMA_NORMAL;
  hdma_usart2_tx.Init.Priority = DMA_PRIORITY_LOW;
  hdma_usart2_tx.Init.FIFOMode = DMA_FIFOMODE_DISABLE;
  if (HAL_DMA_Init(&hdma_usart2_tx) != HAL_OK) Error_Handler();
  __HAL_LINKDMA(h, hdmatx, hdma_usart2_tx);

  HAL_NVIC_SetPriority(USART2_IRQn, 8, 0);
  HAL_NVIC_EnableIRQ(USART2_IRQn);
}

void HAL_CAN_MspInit(CAN_HandleTypeDef *h)
{
  /* CAN2 needs the CAN1 clock too (shared filter bank) */
  __HAL_RCC_CAN1_CLK_ENABLE();
  if (h->Instance == CAN1) {
    af_pin(GPIOD, GPIO_PIN_0 | GPIO_PIN_1, GPIO_AF9_CAN1, GPIO_PULLUP, GPIO_MODE_AF_PP);  /* PD0 RX, PD1 TX */
    HAL_NVIC_SetPriority(CAN1_RX0_IRQn, 7, 0);
    HAL_NVIC_EnableIRQ(CAN1_RX0_IRQn);
  } else if (h->Instance == CAN2) {
    __HAL_RCC_CAN2_CLK_ENABLE();
    af_pin(GPIOB, GPIO_PIN_12 | GPIO_PIN_13, GPIO_AF9_CAN2, GPIO_PULLUP, GPIO_MODE_AF_PP); /* PB12 RX, PB13 TX */
    HAL_NVIC_SetPriority(CAN2_RX0_IRQn, 7, 0);
    HAL_NVIC_EnableIRQ(CAN2_RX0_IRQn);
  }
}

void HAL_CRC_MspInit(CRC_HandleTypeDef *h) { (void)h; __HAL_RCC_CRC_CLK_ENABLE(); }
void HAL_RNG_MspInit(RNG_HandleTypeDef *h) { (void)h; __HAL_RCC_RNG_CLK_ENABLE(); }
