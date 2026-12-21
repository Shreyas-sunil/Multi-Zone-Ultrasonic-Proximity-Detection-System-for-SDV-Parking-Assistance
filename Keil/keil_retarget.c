/* keil_retarget.c - Keil MDK (Arm Compiler 6) only. Replaces Core/Src/syscalls.c,
 * which is written for newlib/GCC and is left out of the Keil project.
 * The firmware prints through its own logger (UART DMA), never through stdio,
 * so semihosting is switched off: a debugger-less board would otherwise stop on
 * a BKPT 0xAB. If armlink reports another semihosting function (L6915E), add a
 * stub for it here. */
#if defined(__ARMCC_VERSION)
#include <stddef.h>

__asm(".global __use_no_semihosting\n\t");

void _sys_exit(int ret) { (void)ret; for (;;) { } }
void _ttywrch(int ch) { (void)ch; }
char *_sys_command_string(char *cmd, int len) { (void)cmd; (void)len; return NULL; }
#endif
