# Keil MDK (µVision 5) project

`ParkAssist_F407.uvprojx` builds the same firmware as the Makefile, with Arm Compiler 6.
The folder, group names and debug settings follow the RVCE *Advanced Embedded System Design Laboratory* manual
(STM32CubeMX "MDK-ARM" layout, ST-Link Debugger, Reset and Run).

## Settings taken from the lab manual

| Setting | Lab manual | This project |
|---|---|---|
| Device | STMicroelectronics > STM32F4 Series > STM32F407 > STM32F407VG > **STM32F407VGTx** | same |
| Project folder | CubeMX output, project file in `MDK-ARM/` | `MDK-ARM/ParkAssist_F407.uvprojx` |
| Project name | no whitespace | `ParkAssist_F407` |
| Source groups | Application/MDK-ARM, Application/User/Core, Drivers/STM32F4xx_HAL_Driver, Drivers/CMSIS | same, plus Application/User/App and Middlewares/FreeRTOS |
| Clock | HSE crystal 8 MHz | HSE 8 MHz to PLL, 168 MHz (`Core/Src/main.c`); Xtal field 8.0 MHz |
| Debug interface | SYS > Debug: Serial Wire | Port **SW** |
| Debug tab | Use: **ST-Link Debugger**, Load Application at Startup, Run to main() | same (stored in `ParkAssist_F407.uvoptx`) |
| Flash Download | Erase Sectors, Program, Verify, **Reset and Run**; RAM for algorithm 0x20000000, size 0x0800; algorithm STM32F4xx Flash 1M | same |
| Build / Load | F7 build, F8 load | same |

## Where this firmware differs from the manual, and why

| Manual | This project | Reason |
|---|---|---|
| Run-Time Environment: CMSIS::CORE and Device::Startup ticked (Experiment 2) | No RTE components. The startup file is a normal file in `MDK-ARM/`, as CubeMX generates it | The repo already bundles CMSIS 6.4.0 and the HAL. Ticking CMSIS::CORE would add a second copy of the CMSIS headers. |
| FreeRTOS through CubeMX, CMSIS_V1 API, HAL time base on TIM1 (Experiment 6) | FreeRTOS V11.2.0 native API; SysTick drives both the HAL tick and the kernel (`Core/Src/stm32f4xx_it.c`) | The firmware was written that way. TIM1 is not used, so it is free for other work. Changing this would be a code change, not a project setting. |
| Linker uses the memory layout from the Target dialog (default) | Scatter file `ParkAssist_F407.sct`, code limited to 0x08000000 to 0x080DFFFF | Flash sector 11 (0x080E0000) holds the saved parameters (`App/Src/params.c`) and must not be overwritten by code. Flash Download still uses Erase Sectors, so sector 11 keeps its data between downloads. |
| Compiler version not stated | **Arm Compiler 6**, MicroLIB off, `keil_retarget.c` turns semihosting off | The FreeRTOS port used is the GCC port, which compiles with Arm Compiler 6 (clang) and not with Arm Compiler 5. |
| Licence not stated | **MDK-Community** licence | The image is about 70 KB. MDK-Lite stops at 32 KB. |

## Files

| File | Replaces (GCC build) | Why |
|---|---|---|
| `startup_stm32f407xx.s` | `Core/Startup/startup_stm32f407xx.s` | ST's MDK-ARM startup (Arm syntax). Stack 0x800 and heap 0x400, the same as the `.ld` file. |
| `ParkAssist_F407.sct` | `STM32F407VGTX_FLASH.ld` | See the table above. CCM RAM not used. |
| `keil_retarget.c` | `Core/Src/syscalls.c` | Turns semihosting off. `syscalls.c` is newlib-only and is not in the project. |
| `ParkAssist_F407.uvoptx` | none | Debugger and flash settings from the manual. µVision rewrites it on close; that is normal. |

## Build and flash

1. Install Keil MDK 5.37 or newer with Arm Compiler 6, and activate the free MDK-Community licence (File > License Management).
2. Pack Installer: install **Keil::STM32F4xx_DFP**. If µVision reports a different pack version, accept the version you have.
3. Open `MDK-ARM/ParkAssist_F407.uvprojx`.
4. Right-click the target name > Options for Target (Alt+F7) and check, once:
   1. Target: ARM Compiler = Use default compiler version 6. Use MicroLIB unticked.
   2. Asm: Assembler Option = armasm (Arm Syntax).
   3. Linker: Use Memory Layout from Target Dialog unticked; scatter file `.\ParkAssist_F407.sct`.
   4. Debug: Use ST-Link Debugger, Load Application at Startup and Run to main() ticked. Settings > Debug: Port = SW.
   5. Settings > Flash Download: Erase Sectors, Program, Verify, Reset and Run; RAM for Algorithm 0x20000000 size 0x0800; STM32F4xx Flash listed.
5. Build (F7). Output: `MDK-ARM/Objects/ParkAssist_F407.axf` and `.hex`.
6. Connect the board through the ST-LINK mini-USB (CN1) and Load (F8). The board starts in CTCC-DA: green and orange LEDs, 5 beeps (main README, section 2).

## Status

Checked here: every C file compiles without warnings under clang with Arm Compiler 6 style flags (`--target=arm-none-eabi -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -std=gnu11 -fshort-enums -fshort-wchar`), every path in the project file exists, and both project files are valid XML.
Not checked here: a build inside µVision with armlink, and a download to the board. If the first build reports an error, send the Build Output text.
