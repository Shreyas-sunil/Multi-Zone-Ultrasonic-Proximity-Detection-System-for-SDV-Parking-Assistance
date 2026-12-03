/**
 * board.h - Pin and peripheral map (report: "Pin and peripheral assignment" table)
 *
 *  Echo RL, RCL, RCR, RR  -> TIM3 CH1..CH4  PB4, PB5, PB0, PB1   (via 2.0k/3.3k dividers)
 *  Echo FL, FR            -> TIM2 CH1, CH2  PA15, PB3            (via 2.0k/3.3k dividers)
 *  Trig zones 0..5        -> PE7..PE12
 *  Trig interferers A, B  -> PE5, PE6  (driven by TIM7, free running)
 *  DS18B20 1-Wire         -> PE14 (open drain, 4.7k pull-up to 3V3)
 *  SSD1306 OLED           -> I2C1 PB6 (SCL), PB9 (SDA), 400 kHz, DMA1 Stream7
 *  Log / parameter UART   -> USART2 PA2 (TX), PA3 (RX), 115200, DMA1 Stream6
 *  CAN1 (sensing node)    -> PD0 (RX), PD1 (TX)
 *  CAN2 (display node)    -> PB12 (RX), PB13 (TX)
 *  Buzzer                 -> PE15 (BC547 low-side switch)
 *  LEDs                   -> PD12 green, PD13 orange, PD14 red, PD15 blue
 *  Reverse-gear button    -> PA0 (blue user button, active high)
 *
 *  Timers: TIM5 = 32-bit 1 MHz timebase + slot scheduler (CC1),
 *          TIM3/TIM2 = 1 MHz input capture (both edges), TIM7 = interferer.
 */
#ifndef BOARD_H
#define BOARD_H
#include "stm32f4xx_hal.h"

#define NZ 6 /* number of zones */

/* Trigger pins: zone i -> PE(7+i) */
#define TRIG_PORT        GPIOE
#define TRIG_PIN(z)      ((uint16_t)(GPIO_PIN_7 << (z)))
#define TRIG_ALL_PINS    (GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11|GPIO_PIN_12)
#define INTF_PORT        GPIOE
#define INTF_A_PIN       GPIO_PIN_5
#define INTF_B_PIN       GPIO_PIN_6

#define OW_PORT          GPIOE
#define OW_PIN           GPIO_PIN_14

#define BUZ_PORT         GPIOE
#define BUZ_PIN          GPIO_PIN_15

#define LED_PORT         GPIOD
#define LED_GREEN        GPIO_PIN_12
#define LED_ORANGE       GPIO_PIN_13
#define LED_RED          GPIO_PIN_14
#define LED_BLUE         GPIO_PIN_15

#define BTN_PORT         GPIOA
#define BTN_PIN          GPIO_PIN_0

#define OLED_I2C_ADDR    (0x3C << 1)

/* CAN identifiers (report: "CAN message and parameter service") */
#define CAN_ID_STATUS    0x3A0u   /* zone status, CAN1 -> CAN2, every 50 ms */
#define CAN_ID_PARAM_REQ 0x6A0u   /* parameter command  -> CAN1 */
#define CAN_ID_PARAM_RSP 0x6A1u   /* parameter response <- CAN1 */

#endif
