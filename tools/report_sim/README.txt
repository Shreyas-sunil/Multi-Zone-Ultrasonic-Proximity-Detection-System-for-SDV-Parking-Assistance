Scripts that produce the figures and simulation numbers in the report.
Needs Python 3 with numpy and matplotlib.

  cd scripts
  mkdir -p figs
  python3 simfig.py   # runs the crosstalk simulation (sim.py) -> figs/fig_sim.png, prints mean/worst ghost rates
  python3 figs2.py    # draws the block, architecture, timing and state-machine figures -> figs/

sim.py     timing model of one HC-SR04 facing an interfering HC-SR04 (sequential, sequential + median, proposed method)
simfig.py  sweeps the interferer period 40 to 75 ms in 0.25 ms steps, 6,000 frames per point, 4 chaotic seeds for the proposed method
figs2.py   matplotlib drawings; the data in Fig. 3(b) is an illustration with made-up points, not a measurement
