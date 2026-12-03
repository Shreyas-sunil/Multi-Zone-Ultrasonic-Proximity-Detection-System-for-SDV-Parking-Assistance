#!/bin/sh
# resources.sh - memory and code size of the algorithm modules on the target
# (arm-none-eabi-gcc, same flags as the firmware), worst-case stack per function,
# and PC execution time per call (host only: on-target cycles come from PERF).
set -e
cd "$(dirname "$0")"
FW=../..
AFLAGS="-mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard -O2 -std=gnu11 -I$FW/App/Inc"
T=$(mktemp -d)
echo "## Resources (static analysis of the ARM build; host timing is NOT on-target timing)"
echo
if command -v arm-none-eabi-gcc >/dev/null 2>&1; then
  echo "| Module | text [B] | data [B] | bss [B] |"; echo "|---|---|---|---|"
  for m in ctcc ida zone_fsm; do
    arm-none-eabi-gcc $AFLAGS -fstack-usage -c $FW/App/Src/$m.c -o $T/$m.o
    arm-none-eabi-size $T/$m.o | awk -v m=$m 'NR==2{printf "| %s.c | %s | %s | %s |\n", m, $1, $2, $3}'
  done
  cat > $T/sz.c <<'C'
#include "ctcc.h"
#include "ida.h"
#include "zone_fsm.h"
char sz_ctcc_track_t[sizeof(ctcc_track_t)];
char sz_ida_t[sizeof(ida_t)];
char sz_ida_avoid_t[sizeof(ida_avoid_t)];
char sz_zfsm_t[sizeof(zfsm_t)];
char sz_ctcc_chaos_t[sizeof(ctcc_chaos_t)];
C
  arm-none-eabi-gcc $AFLAGS -c $T/sz.c -o $T/sz.o
  echo; echo "| State | bytes (ARM) | count | total [B] |"; echo "|---|---|---|---|"
  arm-none-eabi-nm --size-sort -S $T/sz.o | while read -r _a sz _t nm; do n=$(printf "%d" "0x$sz"); s=${nm#sz_}; c=6; [ "$s" = ctcc_chaos_t ] && c=1; echo "| $s | $n | $c | $((n*c)) |"; done
  echo; echo "Worst-case stack per function (bytes, -fstack-usage):"; echo
  echo "| Function | stack [B] |"; echo "|---|---|"
  cat $T/*.su | sort -t'	' -k2 -n -r | head -8 | awk -F'\t' '{split($1,a,":"); printf "| %s | %s |\n", a[4], $2}'
fi
cat > $T/bench.c <<'C'
#include <stdio.h>
#include <time.h>
#include "ctcc.h"
#include "ida.h"
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec+t.tv_nsec*1e-9;}
int main(void){
  ctcc_track_cfg_t c={.vmax=2,.ec=0.02f,.gate=0.06f,.alpha=0.5f,.beta=0.1f,.miss_drop=3}; ctcc_preset(NULL,&c,CM_CTCC_DA);
  ctcc_track_t t; ctcc_track_reset(&t); int N=5000000; volatile int sink=0;
  double t0=now(); for(int i=0;i<N;i++){ sink+=ctcc_track_update(&t,&c,1000000u+55000u*i,1,1.5f+0.001f*(i&3)); } double a=(now()-t0)/N;
  ida_cfg_t ic; ida_default_cfg(&ic); ida_t s; int M=20000; double est=0;
  for(int r=0;r<M;r++){ ida_reset(&s); for(int i=0;i<32;i++){ uint32_t tt=1000000u+55000u*i+(i*7919)%15000; float d=(float)((tt-1000123u)%47300u); ida_observe(&s,&ic,tt,1,(uint32_t)(47300-d+600),0);} s.nnew=8; double q=now(); ida_estimate(&s,&ic); est+=now()-q; }
  printf("\n| Host call (x86, -O2) | time per call |\n|---|---|\n| ctcc_track_update | %.0f ns |\n| ida_estimate (32 readings, full search) | %.1f us |\n", a*1e9, est/M*1e6);
  return sink==-1;
}
C
${CC:-gcc} -O2 -I$FW/App/Inc -o $T/bench $T/bench.c $FW/App/Src/ctcc.c $FW/App/Src/ida.c -lm && $T/bench
echo
echo "On the board, \`PERF\` reports the same steps in CPU cycles (bench test B5)."
rm -rf $T
