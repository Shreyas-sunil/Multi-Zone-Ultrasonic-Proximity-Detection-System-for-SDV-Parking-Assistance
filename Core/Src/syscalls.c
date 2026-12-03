/* syscalls.c - minimal newlib stubs (no file system; output goes through the logger) */
#include <errno.h>
#include <stdint.h>
#include <sys/stat.h>
#include "FreeRTOS.h"
#include "task.h"

extern char _end;            /* from the linker script */
extern char _estack;
extern uint32_t _Min_Stack_Size;
static char *heap_end;

void *_sbrk(ptrdiff_t incr)
{
  char *limit = &_estack - (uint32_t)&_Min_Stack_Size;
  if (!heap_end) heap_end = &_end;
  if (heap_end + incr > limit) { errno = ENOMEM; return (void *)-1; }
  char *prev = heap_end;
  heap_end += incr;
  return prev;
}

/* newlib malloc is only used by printf internals; make it task safe */
void __malloc_lock(struct _reent *r)   { (void)r; vTaskSuspendAll(); }
void __malloc_unlock(struct _reent *r) { (void)r; (void)xTaskResumeAll(); }

int _close(int f) { (void)f; return -1; }
int _fstat(int f, struct stat *st) { (void)f; st->st_mode = S_IFCHR; return 0; }
int _isatty(int f) { (void)f; return 1; }
int _lseek(int f, int p, int d) { (void)f; (void)p; (void)d; return 0; }
int _read(int f, char *p, int n) { (void)f; (void)p; (void)n; return 0; }
int _write(int f, char *p, int n) { (void)f; (void)p; return n; }
int _getpid(void) { return 1; }
int _kill(int p, int s) { (void)p; (void)s; errno = EINVAL; return -1; }
void _exit(int s) { (void)s; for (;;) { } }
