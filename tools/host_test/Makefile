# Host (PC) build of the firmware's HAL-free modules: demo, unit tests,
# Monte Carlo experiments and resource figures. Needs gcc (OpenMP optional).
SIMSRC  = simcore.c simtwo.c
SRC_FW  = ../../App/Src/ctcc.c ../../App/Src/ida.c ../../App/Src/zone_fsm.c
CFLAGS  = -O2 -Wall -Wextra -I../../App/Inc
OMP    ?= -fopenmp
RUNS   ?= 50
EXPS    = sweep nint types detect noise moving ablation roc dist twocar offsets

all: sim_ctcc unit_tests experiments

sim_ctcc: sim_ctcc.c $(SIMSRC) $(SRC_FW)
	$(CC) $(CFLAGS) -o $@ $^ -lm
unit_tests: unit_tests.c simtwo.c $(SRC_FW) ../../App/Src/crc8.c
	$(CC) $(CFLAGS) -fsanitize=address,undefined -Istubs -o $@ $^ -lm
experiments: experiments.c $(SIMSRC) $(SRC_FW)
	$(CC) $(CFLAGS) $(OMP) -o $@ $^ -lm

run: sim_ctcc
	./sim_ctcc
test: unit_tests
	./unit_tests
# full suite: CSV per experiment, then tables + figures (python3 with numpy, pandas, scipy, matplotlib)
results: experiments
	mkdir -p ../results
	for e in $(EXPS); do ./experiments $$e $(RUNS) > ../results/$$e.csv || exit 1; done
	./resources.sh > ../results/resources.md
	python3 ../analysis/analyse.py
resources:
	./resources.sh > ../results/resources.md
clean:
	rm -f sim_ctcc unit_tests experiments *.su
.PHONY: all run test results resources clean
