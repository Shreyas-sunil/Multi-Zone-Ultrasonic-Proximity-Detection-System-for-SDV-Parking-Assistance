# CMake build (STM32CubeIDE 2.x / STM32 VS Code extension / CLion)
#   cmake -B build-cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/gcc-arm-none-eabi.cmake
#   cmake --build build-cmake
cmake_minimum_required(VERSION 3.20)
if(NOT CMAKE_TOOLCHAIN_FILE)
  set(CMAKE_TOOLCHAIN_FILE ${CMAKE_CURRENT_SOURCE_DIR}/cmake/gcc-arm-none-eabi.cmake)
endif()
project(ParkAssist_F407 C ASM)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Debug)
endif()

set(MCU -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard)
set(HAL Drivers/STM32F4xx_HAL_Driver/Src)
set(RTOS Middlewares/Third_Party/FreeRTOS/Source)

file(GLOB CORE_SRC Core/Src/*.c)
file(GLOB APP_SRC App/Src/*.c)
set(HAL_SRC
  ${HAL}/stm32f4xx_hal.c ${HAL}/stm32f4xx_hal_cortex.c ${HAL}/stm32f4xx_hal_rcc.c ${HAL}/stm32f4xx_hal_rcc_ex.c
  ${HAL}/stm32f4xx_hal_gpio.c ${HAL}/stm32f4xx_hal_dma.c ${HAL}/stm32f4xx_hal_dma_ex.c ${HAL}/stm32f4xx_hal_pwr.c
  ${HAL}/stm32f4xx_hal_pwr_ex.c ${HAL}/stm32f4xx_hal_flash.c ${HAL}/stm32f4xx_hal_flash_ex.c ${HAL}/stm32f4xx_hal_tim.c
  ${HAL}/stm32f4xx_hal_tim_ex.c ${HAL}/stm32f4xx_hal_i2c.c ${HAL}/stm32f4xx_hal_uart.c ${HAL}/stm32f4xx_hal_can.c
  ${HAL}/stm32f4xx_hal_crc.c ${HAL}/stm32f4xx_hal_rng.c ${HAL}/stm32f4xx_hal_exti.c)
set(RTOS_SRC
  ${RTOS}/tasks.c ${RTOS}/queue.c ${RTOS}/list.c ${RTOS}/timers.c ${RTOS}/event_groups.c ${RTOS}/stream_buffer.c
  ${RTOS}/portable/GCC/ARM_CM4F/port.c ${RTOS}/portable/MemMang/heap_4.c)

add_executable(${PROJECT_NAME} ${CORE_SRC} ${APP_SRC} ${HAL_SRC} ${RTOS_SRC} Core/Startup/startup_stm32f407xx.s)
target_compile_definitions(${PROJECT_NAME} PRIVATE USE_HAL_DRIVER STM32F407xx)
target_include_directories(${PROJECT_NAME} PRIVATE
  Core/Inc App/Inc Drivers/STM32F4xx_HAL_Driver/Inc Drivers/CMSIS/Device/ST/STM32F4xx/Include
  Drivers/CMSIS/Include ${RTOS}/include ${RTOS}/portable/GCC/ARM_CM4F)
target_compile_options(${PROJECT_NAME} PRIVATE ${MCU} -Wall -Wextra -Wno-unused-parameter
  -fdata-sections -ffunction-sections $<$<CONFIG:Debug>:-Og -g3> $<$<CONFIG:Release>:-O2 -g>
  $<$<COMPILE_LANGUAGE:ASM>:-x assembler-with-cpp>)
target_link_options(${PROJECT_NAME} PRIVATE ${MCU} -specs=nano.specs -specs=nosys.specs
  -T${CMAKE_CURRENT_SOURCE_DIR}/STM32F407VGTX_FLASH.ld -Wl,--gc-sections -Wl,--print-memory-usage
  -Wl,-Map=${PROJECT_NAME}.map)
target_link_libraries(${PROJECT_NAME} PRIVATE c m)
add_custom_command(TARGET ${PROJECT_NAME} POST_BUILD
  COMMAND ${CMAKE_OBJCOPY} -O ihex $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.hex
  COMMAND ${CMAKE_OBJCOPY} -O binary -S $<TARGET_FILE:${PROJECT_NAME}> ${PROJECT_NAME}.bin
  COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${PROJECT_NAME}>)
