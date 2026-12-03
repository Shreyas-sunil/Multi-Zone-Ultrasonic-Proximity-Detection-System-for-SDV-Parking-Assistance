/**
 * stm32f4xx_it.c - Fault and peripheral interrupt handlers.
 * TIM2/3/5/7 handlers live in App/Src/sched.c. SVC and PendSV come from the
 * FreeRTOS port (mapped in FreeRTOSConfig.h).
 */
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

extern CAN_HandleTypeDef  hcan1, hcan2;
extern I2C_HandleTypeDef  hi2c1;
extern DMA_HandleTypeDef  hdma_i2c1_tx, hdma_usart2_tx;
extern UART_HandleTypeDef huart2;
extern void xPortSysTickHandler(void);

void NMI_Handler(void)        { for (;;) { } }
void HardFault_Handler(void)  { for (;;) { } }
void MemManage_Handler(void)  { for (;;) { } }
void BusFault_Handler(void)   { for (;;) { } }
void UsageFault_Handler(void) { for (;;) { } }
void DebugMon_Handler(void)   { }

void SysTick_Handler(void)
{
  HAL_IncTick();
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED) xPortSysTickHandler();
}

void DMA1_Stream6_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_usart2_tx); }
void DMA1_Stream7_IRQHandler(void) { HAL_DMA_IRQHandler(&hdma_i2c1_tx); }
void USART2_IRQHandler(void)       { HAL_UART_IRQHandler(&huart2); }
void I2C1_EV_IRQHandler(void)      { HAL_I2C_EV_IRQHandler(&hi2c1); }
void I2C1_ER_IRQHandler(void)      { HAL_I2C_ER_IRQHandler(&hi2c1); }
void CAN1_RX0_IRQHandler(void)     { HAL_CAN_IRQHandler(&hcan1); }
void CAN2_RX0_IRQHandler(void)     { HAL_CAN_IRQHandler(&hcan2); }
