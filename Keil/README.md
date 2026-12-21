# Keil MDK (µVision 5) project

`ParkAssist_F407.uvprojx` builds the same firmware as the Makefile, with Arm Compiler 6.
It uses the same sources, except for the files below.

| Keil file | Replaces (GCC build) | Why |
|---|---|---|
| `startup_stm32f407xx.s` | `Core/Startup/startup_stm32f407xx.s` | ST's MDK-ARM startup (Arm syntax). Stack 0x800 and heap 0x400, the same as the `.ld` file. |
| `ParkAssist_F407.sct` | `STM32F407VGTX_FLASH.ld` | Code limited to 0x08000000 to 0x080DFFFF, so flash sector 11 stays free for the saved parameters. CCM RAM not used. |
| `keil_retarget.c` | `Core/Src/syscalls.c` | Turns semihosting off. `syscalls.c` is newlib-only and is not in the project. |

FreeRTOS uses the `portable/GCC/ARM_CM4F` port, which is the port FreeRTOS documents for Arm Compiler 6 (armclang).

## What you need

1. Keil MDK 5.37 or newer with **Arm Compiler 6**. MDK-Lite stops at 32 KB of code and this image is about 70 KB, so activate the free **MDK-Community** licence (non-commercial and academic use; File > License Management).
2. The pack **Keil::STM32F4xx_DFP** (Pack Installer, search STM32F407VGTx). If µVision reports a different pack version, accept the version you have.
3. The ST-LINK driver (installed with STM32CubeProgrammer or the ST-LINK USB driver).

## Build and flash

1. Open `Keil/ParkAssist_F407.uvprojx`.
2. Project > Options for Target (Alt+F7). Check these once, because µVision stores some of them in per-user files that are not in Git:
   1. Target: ARM Compiler = **Use default compiler version 6**. Use MicroLIB is **unticked**.
   2. Asm: Assembler Option = **armasm (Arm Syntax)**.
   3. Linker: **Use Memory Layout from Target Dialog** is unticked, and the scatter file is `.\ParkAssist_F407.sct`.
   4. Debug: select **ST-Link Debugger**, then Settings > Debug: Port = **SW** (not JTAG; PA15 and PB3 are sensor echo inputs). Max clock 4 MHz is fine.
   5. Debug > Settings > Flash Download: tick **Reset and Run**. The algorithm **STM32F4xx 1MB Flash** should already be listed; if the list is empty, click Add and pick it.
   6. Utilities: **Use Debug Driver** ticked.
3. Project > Rebuild all target files (F7). Output: `Keil/Objects/ParkAssist_F407.axf` and `.hex`.
4. Plug the Discovery board in through the ST-LINK USB (CN1, mini-USB) and press Flash > Download (F8).
5. The board starts in CTCC-DA: green and orange LEDs, 5 beeps (main README, section 2).

## Status

Checked here: every C file compiles without warnings under clang (`--target=arm-none-eabi -mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard -std=gnu11 -fshort-enums -fshort-wchar`, the same front end as Arm Compiler 6), and every path in the project file exists.
Not checked here: a build inside µVision with armlink, because Keil runs only on Windows. If the first build reports an error, send the Build Output text.
